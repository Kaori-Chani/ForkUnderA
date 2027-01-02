# window-drag

Moving the game's window by its title bar, or sizing it by an edge, without stopping the game (Windows only).

Windows runs a drag inside `DefWindowProc`: from the press on the frame until the button is let go it pumps messages in a
loop of its own, on the thread that called it. That thread is the game's, so no tic ran, no frame was drawn and no packet was
read or sent, from a fraction of a second for a plain click to as long as the title bar was held.

So the press never reaches `DefWindowProc`. The window takes the mouse (`SetCapture`) and each move that arrives in the game's own
message pump places it. A timer running the game from inside Windows' loop was the other way, and was left: the game throws
through its loop to restart or to drop an error, which must not cross Windows' frames.

- `computation/windowdrag_compute.h`: `ComputeDragEdges` (which edges a part of the frame carries), `ComputeDragAction` (what a
  message does to the drag) and `ComputeDraggedRect` (where the window goes), tested.
- `windowdrag.cpp`: the Win32 side. The least size is the one `WndProc`'s own `WM_GETMINMAXINFO` answers.

A drag ends when the button comes up, when a move says it already is, when something else takes the mouse, or when the game goes
fullscreen; Escape puts the window back. While it lasts the pointer stays Windows' own, even in a level that would grab it.

## In-engine hooks

- `win32/i_input.cpp`: `WndProc` offers each message to `HandleMessage` before the input devices.
- `win32/i_mouse.cpp`: `I_CheckNativeMouse` hands `Holding` to `ComputeWantNativeMouse` (`features/mouse-capture`).

## Not the same as Windows' own drag

- The minimize and close buttons, the window's menu and a right-click on the title bar are still Windows', and still hold the
  game while a button is down or the menu is open.
- Shaking the window to minimize the others, and stretching it to the screen's height from its top or bottom edge, are part of
  Windows' loop and are gone.

## Tests

- `fuactl scenarios windowdrag` (Windows): presses the title bar with the button down and keeps it there, then moves, lets go,
  sizes by a corner and escapes, and reads the window's place after each. The build before runs no tic while it is held.
