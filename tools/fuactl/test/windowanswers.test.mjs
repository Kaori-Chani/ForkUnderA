// [Kaori-Chani] windowanswers' verdict.
import { test } from "node:test";
import assert from "node:assert/strict";
import { judgeWindowAnswers } from "../scenarios/windowanswers.mjs";

const look = (minimized, hung = false) => ({ minimized, hung });
const fine = { minimized: { minimized: true, looks: [look(true), look(true)], tics: 400 }, restored: { minimized: false, looks: [look(false)], tics: 400 } };

test("judgeWindowAnswers passes a window that always answered in both states", () => {
  assert.equal(judgeWindowAnswers("vk", fine).failed, 0);
});

test("judgeWindowAnswers fails a running game that Windows gave up on, saying in which state", () => {
  const v = judgeWindowAnswers("vk", { ...fine, minimized: { minimized: true, looks: [look(true), look(true, true)], tics: 400 } });
  assert.equal(v.failed, 1);
  assert.match(v.line, /not responding in 1 of 2 looks while minimized, though it ran 400 tics/);
});

test("judgeWindowAnswers fails a window that never took the state and a game that stopped in it", () => {
  assert.match(judgeWindowAnswers("vk", { ...fine, minimized: { minimized: true, looks: [look(false)], tics: 400 } }).line, /was not minimized throughout/);
  assert.match(judgeWindowAnswers("vk", { ...fine, minimized: { minimized: true, looks: [], tics: 400 } }).line, /was not minimized throughout/);
  assert.match(judgeWindowAnswers("vk", { ...fine, restored: { minimized: false, looks: [look(false)], tics: 3 } }).line, /ran 3 tics while restored/);
});
