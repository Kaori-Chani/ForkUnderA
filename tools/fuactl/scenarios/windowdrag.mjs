// [Kaori-Chani] The window held by its title bar and by its corner: exit 0 when the game keeps running through both, as Windows' own drag loop used to hold every tic, frame and packet until the button was let go.
// [Kaori-Chani] Covered: a press alone, a move that carries the window, a release that lets go of it, a corner that sizes it with the other corner still, and Escape putting it back.
//
// usage:  node scenarios/windowdrag.mjs [port]
import { UdmfMap, wad, mapLumps } from "../src/udmf.mjs";
import { runScenarioIfMain, compareEachLaunch, MUTE } from "../src/template.mjs";
import { engineWindows, gameWindowOf, clientOrigin, postEngineMessages, pressEngineWindow } from "../src/window.mjs";
import { enginePid } from "../src/launch.mjs";
import * as cap from "../src/capture.mjs";
import { mouseLParam, WM_MOUSEMOVE } from "./menumoverepeat.mjs";

export const WM_NCLBUTTONDOWN = 0xa1, WM_LBUTTONUP = 0x202, WM_KEYDOWN = 0x100;
export const HTCAPTION = 2, HTBOTTOMRIGHT = 17, MK_LBUTTON = 1, VK_ESCAPE = 0x1b;
export const MOVE = [60, 40], SIZE = [-90, -70];
// [Kaori-Chani] A second of tics while the button is held, and how long they may take before the game counts as stopped.
export const HELD_TICS = 35, HELD_MS = 6000;

export function buildWindowDragWad() {
  const m = new UdmfMap();
  m.room(0, 0, 512, 256, { heightfloor: 0, heightceiling: 128, texturefloor: "FLOOR4_8", textureceiling: "CEIL3_5", lightlevel: 192 },
    () => ({ side: { texturemiddle: "STARTAN2" } }));
  m.thing({ x: 64, y: 128, angle: 0, type: 1 });
  return wad(mapLumps("MAP01", m));
}

const shifted = (r, [l, t, rt, b]) => ({ left: r.left + l, top: r.top + t, right: r.right + rt, bottom: r.bottom + b });
const text = (r) => (r ? `${r.left},${r.top},${r.right},${r.bottom}` : "no window");

// [Kaori-Chani] Where the window should stand after each step, from where it began.
export function wantedRects(start) {
  const moved = shifted(start, [...MOVE, ...MOVE]);
  const sized = shifted(moved, [0, 0, ...SIZE]);
  return { pressed: start, moved, released: moved, sized, reverted: sized };
}

// [Kaori-Chani] The verdict from `stopped`, the hold the game stopped in or null, and the window's rect after each step.
export function judgeWindowDrag(label, { stopped = null, start, rects = {} }) {
  if (stopped) return { line: `FAIL ${label}: the game ran no ${HELD_TICS} tics in ${HELD_MS / 1000} s with the ${stopped} held`, failed: 1 };
  const wrong = Object.entries(wantedRects(start)).filter(([step, want]) => text(rects[step]) !== text(want))
    .map(([step, want]) => `${step} at ${text(rects[step])}, not ${text(want)}`);
  if (wrong.length) return { line: `FAIL ${label}: the window ${wrong.join("; ")}`, failed: 1 };
  return { line: `PASS ${label}: the game ran on with the title bar and the corner held, and the window moved, sized, let go and went back`, failed: 0 };
}

export async function judgeLaunch(c, inst, label) {
  const pid = enginePid(inst);
  const rectNow = () => gameWindowOf(engineWindows().windows, pid)?.rect ?? null;
  const post = (...messages) => postEngineMessages(pid, messages, { gameOnly: true });
  const runsOn = () => cap.waitTics(c, HELD_TICS, { timeoutMs: HELD_MS }).then(() => true, () => false);
  const settle = () => cap.waitTics(c, 5);
  const start = rectNow();
  if (!start) return { line: `FAIL ${label}: the engine has no game window`, failed: 1 };
  const rects = {};
  const grab = [(start.left + start.right) >> 1, start.top + 12];
  // [Kaori-Chani] A move names a pixel of the client area, which the window carries with it, so a grab's own pixel stays the same one.
  const client = ([x, y], origin) => mouseLParam(x - origin.x, y - origin.y);
  const origin = clientOrigin(pid);

  if (!pressEngineWindow(pid, [WM_NCLBUTTONDOWN, HTCAPTION, mouseLParam(...grab)])) return { line: `FAIL ${label}: the press could not be made`, failed: 1 };
  if (!(await runsOn())) return judgeWindowDrag(label, { stopped: "title bar", start });
  rects.pressed = rectNow();
  post([WM_MOUSEMOVE, MK_LBUTTON, client([grab[0] + MOVE[0], grab[1] + MOVE[1]], origin)]);
  await settle();
  rects.moved = rectNow();
  // [Kaori-Chani] Let go where the window was last carried to, then a move with the button up, which must not carry it.
  post([WM_LBUTTONUP, 0, client(grab, origin)], [WM_MOUSEMOVE, 0, client([grab[0] + 25, grab[1] + 25], origin)]);
  await settle();
  rects.released = rectNow();

  const corner = [rects.released.right - 3, rects.released.bottom - 3];
  const at = clientOrigin(pid);
  const press = [WM_NCLBUTTONDOWN, HTBOTTOMRIGHT, mouseLParam(...corner)];
  const drag = [WM_MOUSEMOVE, MK_LBUTTON, client([corner[0] + SIZE[0], corner[1] + SIZE[1]], at)];
  post(press, drag);
  if (!(await runsOn())) return judgeWindowDrag(label, { stopped: "corner", start });
  post([WM_LBUTTONUP, 0, drag[2]]);
  await settle();
  rects.sized = rectNow();

  post([WM_NCLBUTTONDOWN, HTCAPTION, mouseLParam(...grab)], [WM_MOUSEMOVE, MK_LBUTTON, client([grab[0] - 30, grab[1] + 30], at)], [WM_KEYDOWN, VK_ESCAPE, 0x10001]);
  await settle();
  rects.reverted = rectNow();
  return judgeWindowDrag(label, { start, rects });
}

// [Kaori-Chani] The window takes the posted messages, with use_mouse on as a player has it.
export const SIDES = [{ name: "vk", launchCvars: { ...MUTE, use_mouse: 1 }, windowMessages: true }];

runScenarioIfMain(import.meta.url, () => ({ name: "windowdrag", wad: buildWindowDragWad(), maps: ["MAP01"], sides: SIDES, needs: ["windows"], judgeLaunch }),
  compareEachLaunch);
