// [Kaori-Chani] joincheck's bulk wad, its count of tics and its verdict.
import { test } from "node:test";
import assert from "node:assert/strict";
import { buildJoinCheckWad, withBulkLump, ticsWatched, judgeJoinCheck } from "../scenarios/joincheck.mjs";

test("withBulkLump adds one lump that is the file's end and leaves the rest where they were", () => {
  const small = buildJoinCheckWad(), lumps = small.readInt32LE(4), dir = small.readInt32LE(8);
  const big = withBulkLump(small, 5000);
  assert.equal(big.readInt32LE(4), lumps + 1);
  assert.equal(big.readInt32LE(8), dir);
  assert.deepEqual(big.subarray(12, dir + lumps * 16), small.subarray(12, dir + lumps * 16));
  const row = big.subarray(dir + lumps * 16);
  assert.equal(row.length, 16);
  assert.equal(row.readInt32LE(0), big.length);
  assert.equal(row.readInt32LE(4), 5000);
  assert.equal(row.toString("latin1", 8).replace(/\0+$/, ""), "ZXBULK");
});

test("ticsWatched counts only what was heard in the watched time", () => {
  assert.equal(ticsWatched([{ ms: 5, tic: 100 }, { ms: 400, tic: 114 }, { ms: 2600, tic: 200 }], 700), 14);
  assert.equal(ticsWatched([{ ms: 900, tic: 100 }], 700), 0);
});

test("judgeJoinCheck fails a held game, a join that never landed and a read too short to tell", () => {
  const ran = [{ ms: 5, tic: 100 }, { ms: 990, tic: 134 }];
  assert.equal(judgeJoinCheck("held", { readMs: 2000, answers: ran, joined: true }).failed, 0);
  const held = judgeJoinCheck("held", { readMs: 2000, answers: [{ ms: 5, tic: 100 }, { ms: 90, tic: 103 }, { ms: 4000, tic: 140 }], joined: true });
  assert.equal(held.failed, 1);
  assert.match(held.line, /ran 3 tics in the first 1000 ms of a join that reads for 2000 \(at least 21\)/);
  assert.match(judgeJoinCheck("held", { readMs: 2000, answers: ran, joined: false }).line, /never landed/);
  assert.match(judgeJoinCheck("held", { readMs: 100, answers: ran, joined: true }).line, /too fast to judge/);
});
