// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Doruk-Aksoy
//
// [Doruk-Aksoy] Keeps the startup window answering and saying what it does while a long step runs (README.md).

#ifndef ZX_STARTUP_H
#define ZX_STARTUP_H

namespace zx { namespace startup {

// [Doruk-Aksoy] The startup window is up from Begin to End; a beat outside them does nothing.
void Begin();
void End();

// [Kaori-Chani] A restart loads behind the game's own window from here to End, which its beats keep answering and say nothing in.
void BeginRestart();

// [Doruk-Aksoy] Called from the main thread for each item of a long step, `total` 0 when it is not known.
void Beat(const char *work, unsigned done, unsigned total = 0);

}} // namespace zx::startup

#endif // ZX_STARTUP_H
