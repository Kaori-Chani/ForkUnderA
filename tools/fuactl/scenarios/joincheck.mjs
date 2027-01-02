// [Kaori-Chani] A join from the browser to a server whose wad is a gigabyte the client already has: exit 0 when the client's game runs on while the wad is read against the server's digest, which used to hold every tic and frame until it was done, and the join then lands.
//
// usage:  node scenarios/joincheck.mjs [port]
import crypto from "node:crypto";
import fs from "node:fs";
import path from "node:path";
import { UdmfMap, wad, mapLumps } from "../src/udmf.mjs";
import { runScenarioIfMain, compareNetplay } from "../src/template.mjs";
import { clientLaunch, closeNetplay, joinThroughBrowser, launchNetplay } from "../src/netplay.mjs";
import { launchInstance, slashed } from "../src/launch.mjs";
import { attach } from "../src/session.mjs";
import { tempDir } from "../src/tempdir.mjs";
import * as cap from "../src/capture.mjs";

export const BULK_BYTES = 2 ** 30;
// [Kaori-Chani] The part of the read's own time the game is watched for, and the part of that time's tics it must run.
export const WATCHED = 0.5, KEPT = 0.6, TICRATE = 35;
// [Kaori-Chani] A read shorter than this is over before a held game could be told from a running one.
export const LEAST_READ_MS = 700;

export function buildJoinCheckWad() {
  const m = new UdmfMap();
  m.room(0, 0, 768, 768, { heightfloor: 0, heightceiling: 256, texturefloor: "FLOOR4_8", textureceiling: "CEIL3_5", lightlevel: 192 },
    () => ({ side: { texturemiddle: "STARTAN2" } }));
  for (const [i, y] of [[1, 128], [2, 256], [3, 384], [4, 512]]) m.thing({ x: 128, y, angle: 0, type: i });
  return wad(mapLumps("MAP01", m));
}

// [Kaori-Chani] A wad's start with one more lump, ZXBULK, in its directory, whose `bytes` of zeros are the file's own end.
export function withBulkLump(small, bytes) {
  const lumps = small.readInt32LE(4), dir = small.readInt32LE(8);
  const head = Buffer.from(small.subarray(0, dir)), rows = small.subarray(dir, dir + lumps * 16), row = Buffer.alloc(16);
  head.writeInt32LE(lumps + 1, 4);
  row.writeInt32LE(dir + rows.length + 16, 0);
  row.writeInt32LE(bytes, 4);
  row.write("ZXBULK", 8, "latin1");
  return Buffer.concat([head, rows, row]);
}

function writeBulkWad(file) {
  const start = withBulkLump(buildJoinCheckWad(), BULK_BYTES);
  fs.writeFileSync(file, start);
  fs.truncateSync(file, start.length + BULK_BYTES);
}

// [Kaori-Chani] How long this machine takes to read the file through MD5, in the engine's own block size.
function readMs(file) {
  const fd = fs.openSync(file, "r"), block = Buffer.alloc(65536), hash = crypto.createHash("md5"), start = Date.now();
  for (let n; (n = fs.readSync(fd, block, 0, block.length, null)) > 0;) hash.update(block.subarray(0, n));
  fs.closeSync(fd);
  return Date.now() - start;
}

// [Kaori-Chani] The tics the game ran in the watched time, from its answers ({ms, tic} since the join was asked for); one that came later tells nothing, as a held game answers when it is let go.
export function ticsWatched(answers, watchedMs) {
  const tics = answers.filter((a) => a.ms <= watchedMs).map((a) => a.tic);
  return tics.length ? Math.max(...tics) - tics[0] : 0;
}

export function judgeJoinCheck(label, { readMs: ms, answers, joined }) {
  if (ms < LEAST_READ_MS) return { line: `FAIL ${label}: the wad was read in ${ms} ms, too fast to judge by`, failed: 1 };
  const watched = Math.round(ms * WATCHED), ran = ticsWatched(answers, watched), least = Math.floor((watched * TICRATE * KEPT) / 1000);
  if (ran < least) return { line: `FAIL ${label}: the game ran ${ran} tics in the first ${watched} ms of a join that reads for ${ms} (at least ${least})`, failed: 1 };
  if (!joined) return { line: `FAIL ${label}: the join never landed`, failed: 1 };
  return { line: `PASS ${label}: the game ran ${ran} tics in the first ${watched} ms of a join that reads for ${ms} (at least ${least}), and the join landed`, failed: 0 };
}

// [Kaori-Chani] The game's tic over and over until `done()`, each with when it was heard.
async function watchTics(c, done) {
  const answers = [], start = Date.now();
  while (!done()) {
    const r = await c.rpc("sim.tic", {}).catch(() => null);
    if (r) answers.push({ ms: Date.now() - start, tic: cap.ticOf(r) });
    await cap.sleep(15);
  }
  return answers;
}

export async function judgeNetplay(set, label) {
  const dir = tempDir("joincheck-"), file = path.join(dir, "zxbulk.wad");
  writeBulkWad(file);
  const ms = readMs(file);
  const second = await launchNetplay({ iwad: set.iwad, map: "MAP01", files: [file], players: 0, basePort: set.basePort + 12, gamePort: set.gamePort + 12 });
  let watcher = null;
  try {
    const inst = await launchInstance(clientLaunch(second, 0, { files: [], via: "browser", cvars: { cl_fua_download_dir: slashed(dir), cl_fua_downloadsites: "" } }));
    const c = await attach(inst);
    second.clients.push({ inst, c, role: "player", player: -1 });
    watcher = await attach(inst);
    let answers = null, over = false;
    const exec = (conn, text, opts) => {
      if (text === "fua_join_selected_server") {
        answers = watchTics(watcher, () => over);
        cap.sleep(ms).then(() => { over = true; });
      }
      return cap.exec(conn, text, opts);
    };
    const joined = await joinThroughBrowser(c, `127.0.0.1:${second.gamePort}`, { exec }).then(() => true, () => false);
    return judgeJoinCheck(label, { readMs: ms, answers: (await answers) ?? [], joined });
  } finally {
    watcher?.close();
    await closeNetplay(second);
    fs.rmSync(file, { force: true });
  }
}

export const CONFIGS = [{ name: "held", players: 0 }];

// [Kaori-Chani] Run on its own, since a scenario beside it in the same process may hold up the questions this one times the game by.
export const compareJoinCheck = Object.assign((opts) => compareNetplay(opts), { netgame: true, judgedAlone: true, alone: true });

runScenarioIfMain(import.meta.url, () => ({ name: "joincheck", wad: buildJoinCheckWad(), maps: ["MAP01"], configs: CONFIGS, judgeNetplay }), compareJoinCheck);
