// [Kaori-Chani] windowdrag's wanted places and its verdict.
import { test } from "node:test";
import assert from "node:assert/strict";
import { wantedRects, judgeWindowDrag, SIDES } from "../scenarios/windowdrag.mjs";

const START = { left: 100, top: 200, right: 900, bottom: 700 };

test("wantedRects carries the whole window by its title bar and its far corner alone by the corner", () => {
  const want = wantedRects(START);
  assert.deepEqual(want.pressed, START);
  assert.deepEqual(want.moved, { left: 160, top: 240, right: 960, bottom: 740 });
  assert.deepEqual(want.released, want.moved);
  assert.deepEqual(want.sized, { left: 160, top: 240, right: 870, bottom: 670 });
  assert.deepEqual(want.reverted, want.sized);
});

test("judgeWindowDrag fails a game that stopped under a hold, naming what was held", () => {
  const v = judgeWindowDrag("vk", { stopped: "title bar", start: START });
  assert.equal(v.failed, 1);
  assert.match(v.line, /no 35 tics in 6 s with the title bar held/);
});

test("judgeWindowDrag passes the wanted places and names each step that is elsewhere or has no window", () => {
  const rects = wantedRects(START);
  assert.equal(judgeWindowDrag("vk", { start: START, rects }).failed, 0);
  const v = judgeWindowDrag("vk", { start: START, rects: { ...rects, moved: START, sized: null } });
  assert.equal(v.failed, 1);
  assert.match(v.line, /moved at 100,200,900,700, not 160,240,960,740; sized at no window/);
});

test("windowdrag's side takes window messages with the mouse on", () => {
  assert.equal(SIDES[0].windowMessages, true);
  assert.equal(SIDES[0].launchCvars.use_mouse, 1);
});
