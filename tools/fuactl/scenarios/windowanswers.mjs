// [Kaori-Chani] A window nobody touches, minimized and then restored: exit 0 when Windows never counts it as not responding, as it did after five quiet seconds of a game that ran on, putting a blank window in its place.
//
// usage:  node scenarios/windowanswers.mjs [port]
import { runScenarioIfMain, compareEachLaunch, MUTE } from "../src/template.mjs";
import { engineWindows, gameWindowOf, postEngineMessages } from "../src/window.mjs";
import { enginePid } from "../src/launch.mjs";
import * as cap from "../src/capture.mjs";
import { buildWindowDragWad } from "./windowdrag.mjs";

export const WM_SYSCOMMAND = 0x112, SC_MINIMIZE = 0xf020, SC_RESTORE = 0xf120;
// [Kaori-Chani] Windows gives up on a window after 5 s, so each state is watched for more than two of those.
export const WATCH_MS = 12000;

// [Kaori-Chani] The verdict from each state's looks at the window, { minimized, hung }, and the tics the game ran in it.
export function judgeWindowAnswers(label, states) {
  const faults = [];
  for (const [name, { minimized, looks, tics }] of Object.entries(states)) {
    if (!looks.length || looks.some((l) => l.minimized !== minimized)) faults.push(`the window was not ${name} throughout`);
    else if (tics < 35) faults.push(`the game ran ${tics} tics while ${name}`);
    const hung = looks.filter((l) => l.hung).length;
    if (hung) faults.push(`Windows called it not responding in ${hung} of ${looks.length} looks while ${name}, though it ran ${tics} tics`);
  }
  return faults.length ? { line: `FAIL ${label}: ${faults.join("; ")}`, failed: 1 }
    : { line: `PASS ${label}: Windows took it as answering in every look, ${Object.keys(states).join(" and ")}`, failed: 0 };
}

async function watch(c, pid, minimized) {
  const looks = [], from = cap.ticOf(await c.rpc("sim.tic")), end = Date.now() + WATCH_MS;
  while (Date.now() < end) {
    await cap.sleep(500);
    const w = gameWindowOf(engineWindows().windows, pid);
    looks.push({ minimized: w?.minimized, hung: w?.hung });
  }
  return { minimized, looks, tics: cap.ticOf(await c.rpc("sim.tic")) - from };
}

export async function judgeLaunch(c, inst, label) {
  const pid = enginePid(inst), states = {};
  for (const [name, command, minimized] of [["minimized", SC_MINIMIZE, true], ["restored", SC_RESTORE, false]]) {
    postEngineMessages(pid, [[WM_SYSCOMMAND, command, 0]], { gameOnly: true });
    await cap.sleep(500);
    states[name] = await watch(c, pid, minimized);
  }
  return judgeWindowAnswers(label, states);
}

export const SIDES = [{ name: "vk", launchCvars: { ...MUTE, fua_render_in_background: 1 }, windowMessages: true }];

runScenarioIfMain(import.meta.url, () => ({ name: "windowanswers", wad: buildWindowDragWad(), maps: ["MAP01"], sides: SIDES, needs: ["windows"], judgeLaunch }),
  compareEachLaunch);
