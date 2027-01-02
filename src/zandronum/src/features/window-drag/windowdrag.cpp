// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 Kaori Ishida

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>

#define USE_WINDOWS_DWORD
#include "features/window-drag/windowdrag.h"
#include "features/window-drag/computation/windowdrag_compute.h"
#include "i_input.h"
#include "mcp_bridge.h"
#include "v_video.h"

namespace zx { namespace windowdrag {

namespace {

static_assert(HIT_CAPTION == HTCAPTION && HIT_LEFT == HTLEFT && HIT_RIGHT == HTRIGHT && HIT_TOP == HTTOP && HIT_TOPLEFT == HTTOPLEFT
	&& HIT_TOPRIGHT == HTTOPRIGHT && HIT_BOTTOM == HTBOTTOM && HIT_BOTTOMLEFT == HTBOTTOMLEFT && HIT_BOTTOMRIGHT == HTBOTTOMRIGHT,
	"windowdrag_compute.h names the frame's parts as winuser.h does");

Drag g_drag;
// [Kaori-Chani] True while a press is being taken, before the window has the mouse.
bool g_taking = false;

Event EventOf(UINT message, WPARAM wParam)
{
	switch (message)
	{
	case WM_NCLBUTTONDOWN:		return Event::Press;
	case WM_MOUSEMOVE:			return Event::Move;
	case WM_LBUTTONUP:			return Event::Release;
	case WM_CAPTURECHANGED:		return Event::Lost;
	case WM_KEYDOWN:			return wParam == VK_ESCAPE ? Event::Escape : Event::Other;
	default:					return Event::Other;
	}
}

// [Kaori-Chani] The pointer as the message has it, not as it is now, so moves are followed in the order they were made.
Point PointerOf(HWND window, LPARAM lParam)
{
	POINT at = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
	ClientToScreen(window, &at);
	return { at.x, at.y };
}

Rect WorkArea(Point at)
{
	MONITORINFO info = { sizeof(info) };
	GetMonitorInfo(MonitorFromPoint({ at.x, at.y }, MONITOR_DEFAULTTONEAREST), &info);
	return { info.rcWork.left, info.rcWork.top, info.rcWork.right, info.rcWork.bottom };
}

// [Kaori-Chani] The least size WndProc's own WM_GETMINMAXINFO gives, asked for as Windows' drag asks.
Point LeastSize(HWND window)
{
	MINMAXINFO info = {};
	info.ptMinTrackSize = { GetSystemMetrics(SM_CXMINTRACK), GetSystemMetrics(SM_CYMINTRACK) };
	SendMessage(window, WM_GETMINMAXINFO, 0, (LPARAM)&info);
	return { info.ptMinTrackSize.x, info.ptMinTrackSize.y };
}

void Place(HWND window, const Rect &to)
{
	RECT now;
	// [Kaori-Chani] Placing a window makes Windows repeat the last move, so placing it where it is would never let the message pump run dry.
	if (!GetWindowRect(window, &now) || to == Rect{ now.left, now.top, now.right, now.bottom })
		return;
	const UINT moved = g_drag.edges == EDGE_ALL ? SWP_NOSIZE : 0;
	SetWindowPos(window, NULL, to.left, to.top, to.right - to.left, to.bottom - to.top, SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_NOACTIVATE | moved);
}

void Begin(HWND window, unsigned edges, LPARAM lParam)
{
	RECT now;
	if (!GetWindowRect(window, &now))
		return;
	g_taking = true;
	// [Kaori-Chani] A press on the title bar brings the window to the front only through the handling this replaces, and a hands-off instance never comes to the front.
	if (!MCP_InputLocked())
		SetForegroundWindow(window);
	// [Kaori-Chani] Coming to the front by an edge has already grabbed the mouse for the game, which hands it back here.
	I_CheckNativeMouse(false);
	SetCapture(window);
	g_drag.edges = edges;
	g_drag.grab = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
	g_drag.start = { now.left, now.top, now.right, now.bottom };
	g_taking = false;
}

void End()
{
	// [Kaori-Chani] Cleared first, since letting go of the mouse sends WM_CAPTURECHANGED before it returns.
	g_drag = Drag();
	ReleaseCapture();
}

} // namespace

bool Holding()
{
	return g_taking || g_drag.edges != EDGE_NONE;
}

bool HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam, LRESULT *result)
{
	const Event event = EventOf(message, wParam);
	if (event == Event::Other || (event != Event::Press && g_drag.edges == EDGE_NONE))
		return false;

	*result = 0;
	const unsigned pressed = event == Event::Press ? ComputeDragEdges((int)wParam) : EDGE_NONE;
	const bool fullscreen = screen != NULL && screen->IsFullscreen();
	const Action action = ComputeDragAction(g_drag, event, pressed, (wParam & MK_LBUTTON) != 0, fullscreen);
	switch (action)
	{
	case Action::Pass:
		return false;

	case Action::Begin:
		Begin(window, pressed, lParam);
		return true;

	case Action::Follow:
	case Action::Finish:
		{
			const Point at = PointerOf(window, lParam);
			Place(window, ComputeDraggedRect(g_drag, at, WorkArea(at), LeastSize(window)));
		}
		if (action == Action::Finish)
			End();
		return true;

	case Action::Revert:
		Place(window, g_drag.start);
		End();
		return true;

	case Action::Drop:
		End();
		return true;

	case Action::Abandon:
		g_drag = Drag();
		return false;
	}
	return false;
}

} } // namespace zx::windowdrag
