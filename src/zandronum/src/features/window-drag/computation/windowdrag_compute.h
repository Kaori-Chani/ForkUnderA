// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 Kaori Ishida
//
// [Kaori-Chani] Moving and sizing the window by its frame without Windows' own drag loop, which holds the whole game until the button is let go.
#ifndef ZX_WINDOWDRAG_COMPUTE_H
#define ZX_WINDOWDRAG_COMPUTE_H

namespace zx { namespace windowdrag {

// [Kaori-Chani] The edges of the window a drag carries: all four when it is moved, one or two when it is sized, none when the press is not ours.
enum : unsigned
{
	EDGE_NONE = 0,
	EDGE_LEFT = 1,
	EDGE_TOP = 2,
	EDGE_RIGHT = 4,
	EDGE_BOTTOM = 8,
	EDGE_ALL = 15,
};

// [Kaori-Chani] Windows' names (winuser.h) for the parts of a frame, which windowdrag.cpp asserts are the same numbers.
enum : int
{
	HIT_CAPTION = 2,
	HIT_LEFT = 10,
	HIT_RIGHT = 11,
	HIT_TOP = 12,
	HIT_TOPLEFT = 13,
	HIT_TOPRIGHT = 14,
	HIT_BOTTOM = 15,
	HIT_BOTTOMLEFT = 16,
	HIT_BOTTOMRIGHT = 17,
};

struct Point
{
	int x, y;
};

struct Rect
{
	int left, top, right, bottom;
};

inline bool operator==(const Point &a, const Point &b) { return a.x == b.x && a.y == b.y; }
inline bool operator==(const Rect &a, const Rect &b)
{
	return a.left == b.left && a.top == b.top && a.right == b.right && a.bottom == b.bottom;
}

// [Kaori-Chani] What a window message is to a drag.
enum class Event { Other, Press, Move, Release, Lost, Escape };

// [Kaori-Chani] What to do about it: Pass leaves the message to everyone else, and Abandon ends the drag and passes it on too.
enum class Action { Pass, Begin, Follow, Finish, Drop, Abandon, Revert };

struct Drag
{
	unsigned edges = EDGE_NONE;   // [Kaori-Chani] EDGE_NONE while nothing is dragged.
	Point grab = { 0, 0 };        // [Kaori-Chani] Where the button went down, in screen pixels.
	Rect start = { 0, 0, 0, 0 };  // [Kaori-Chani] The window then.
};

// [Kaori-Chani] The edges a press on that part of the frame drags, EDGE_NONE for the buttons, the menu and everything else left to Windows.
unsigned ComputeDragEdges(int hit);

// [Kaori-Chani] `pressed` is the edges under a Press, `buttonHeld` whether a Move says the left button is still down.
Action ComputeDragAction(const Drag &drag, Event event, unsigned pressed, bool buttonHeld, bool fullscreen);

// [Kaori-Chani] The window with the pointer at `at`, on a screen whose free area is `work`: the title bar stays reachable, and sizing stops at `least` with the other edge where it was.
Rect ComputeDraggedRect(const Drag &drag, Point at, const Rect &work, Point least);

} } // namespace zx::windowdrag

#endif // ZX_WINDOWDRAG_COMPUTE_H
