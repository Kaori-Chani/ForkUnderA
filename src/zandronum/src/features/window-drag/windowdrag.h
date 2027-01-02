// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 Kaori Ishida
//
// [Kaori-Chani] Moving and sizing the game's window while the game runs on (Windows only), see this feature's README.
#ifndef ZX_WINDOWDRAG_H
#define ZX_WINDOWDRAG_H

#include <windows.h>

namespace zx { namespace windowdrag {

// [Kaori-Chani] WndProc's first look at each message: true when a drag took it, and `result` is then what to return.
bool HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam, LRESULT *result);

// [Kaori-Chani] Whether the player has hold of the window's frame, through which the pointer stays Windows' own.
bool Holding();

} } // namespace zx::windowdrag

#endif // ZX_WINDOWDRAG_H
