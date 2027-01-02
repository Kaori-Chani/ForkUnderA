// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 Kaori Ishida

#include "features/window-drag/computation/windowdrag_compute.h"

#include <algorithm>

namespace zx { namespace windowdrag {

unsigned ComputeDragEdges(int hit)
{
	switch (hit)
	{
	case HIT_CAPTION:		return EDGE_ALL;
	case HIT_LEFT:			return EDGE_LEFT;
	case HIT_RIGHT:			return EDGE_RIGHT;
	case HIT_TOP:			return EDGE_TOP;
	case HIT_TOPLEFT:		return EDGE_TOP | EDGE_LEFT;
	case HIT_TOPRIGHT:		return EDGE_TOP | EDGE_RIGHT;
	case HIT_BOTTOM:		return EDGE_BOTTOM;
	case HIT_BOTTOMLEFT:	return EDGE_BOTTOM | EDGE_LEFT;
	case HIT_BOTTOMRIGHT:	return EDGE_BOTTOM | EDGE_RIGHT;
	default:				return EDGE_NONE;
	}
}

Action ComputeDragAction(const Drag &drag, Event event, unsigned pressed, bool buttonHeld, bool fullscreen)
{
	if (event == Event::Press)
		return pressed != EDGE_NONE && !fullscreen ? Action::Begin : Action::Pass;
	if (drag.edges == EDGE_NONE || event == Event::Other)
		return Action::Pass;
	if (event == Event::Lost)
		return Action::Abandon;
	// [Kaori-Chani] Alt+Enter mid-drag leaves no frame to hold, and the window is the screen's size now.
	if (fullscreen)
		return Action::Drop;
	if (event == Event::Escape)
		return Action::Revert;
	if (event == Event::Release)
		return Action::Finish;
	// [Kaori-Chani] A release that went elsewhere shows as a move with the button up, which must not keep the window on the pointer.
	return buttonHeld ? Action::Follow : Action::Drop;
}

Rect ComputeDraggedRect(const Drag &drag, Point at, const Rect &work, Point least)
{
	Rect out = drag.start;
	// [Kaori-Chani] Windows repeats a move in place as windows change, and a plain click must leave the window alone, even one partly off the screen.
	if (at == drag.grab)
		return out;

	if (drag.edges == EDGE_ALL)
	{
		// [Kaori-Chani] The pointer counts only as far as the free area's edge, as in Windows' own drag, or the title bar could be left under the taskbar.
		const int dx = std::max(work.left, std::min(at.x, work.right - 1)) - drag.grab.x;
		const int dy = std::max(work.top, std::min(at.y, work.bottom - 1)) - drag.grab.y;
		const int top = std::max(out.top + dy, work.top);
		return { out.left + dx, top, out.right + dx, top + (out.bottom - out.top) };
	}

	const int dx = at.x - drag.grab.x, dy = at.y - drag.grab.y;
	if (drag.edges & EDGE_LEFT)
		out.left = std::min(out.left + dx, out.right - least.x);
	if (drag.edges & EDGE_RIGHT)
		out.right = std::max(out.right + dx, out.left + least.x);
	if (drag.edges & EDGE_TOP)
		out.top = std::min(std::max(out.top + dy, work.top), out.bottom - least.y);
	if (drag.edges & EDGE_BOTTOM)
		out.bottom = std::max(out.bottom + dy, out.top + least.y);
	return out;
}

} } // namespace zx::windowdrag
