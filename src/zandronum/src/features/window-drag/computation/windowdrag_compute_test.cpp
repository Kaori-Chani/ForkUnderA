// [Kaori-Chani] Tests for windowdrag_compute: what a press on the window's frame drags, when it ends, and where the window goes.
#include <gtest/gtest.h>

#include "features/window-drag/computation/windowdrag_compute.h"

using namespace zx::windowdrag;

namespace {

const Rect WORK = { 0, 0, 1920, 1040 };
const Rect START = { 100, 200, 900, 700 };
const Point LEAST = { 336, 239 };

Drag Held(unsigned edges, Point grab = { 500, 210 })
{
	Drag d;
	d.edges = edges;
	d.grab = grab;
	d.start = START;
	return d;
}

Rect Dragged(unsigned edges, int dx, int dy)
{
	return ComputeDraggedRect(Held(edges), { 500 + dx, 210 + dy }, WORK, LEAST);
}

TEST(WindowDrag, EachPartOfTheFrameDragsItsEdges)
{
	EXPECT_EQ(ComputeDragEdges(HIT_CAPTION), EDGE_ALL);
	EXPECT_EQ(ComputeDragEdges(HIT_LEFT), EDGE_LEFT);
	EXPECT_EQ(ComputeDragEdges(HIT_RIGHT), EDGE_RIGHT);
	EXPECT_EQ(ComputeDragEdges(HIT_TOP), EDGE_TOP);
	EXPECT_EQ(ComputeDragEdges(HIT_BOTTOM), EDGE_BOTTOM);
	EXPECT_EQ(ComputeDragEdges(HIT_TOPLEFT), EDGE_TOP | EDGE_LEFT);
	EXPECT_EQ(ComputeDragEdges(HIT_TOPRIGHT), EDGE_TOP | EDGE_RIGHT);
	EXPECT_EQ(ComputeDragEdges(HIT_BOTTOMLEFT), EDGE_BOTTOM | EDGE_LEFT);
	EXPECT_EQ(ComputeDragEdges(HIT_BOTTOMRIGHT), EDGE_BOTTOM | EDGE_RIGHT);
}

TEST(WindowDrag, ButtonsMenuAndClientAreLeftToWindows)
{
	// [Kaori-Chani] HTNOWHERE, HTCLIENT, HTSYSMENU, HTMINBUTTON, HTMAXBUTTON, HTBORDER, HTCLOSE and HTERROR.
	for (int hit : { 0, 1, 3, 8, 9, 18, 20, -2 })
		EXPECT_EQ(ComputeDragEdges(hit), EDGE_NONE) << hit;
}

TEST(WindowDrag, APressBeginsOnlyOnTheFrameOfAWindow)
{
	const Drag none;
	EXPECT_EQ(ComputeDragAction(none, Event::Press, EDGE_ALL, true, false), Action::Begin);
	EXPECT_EQ(ComputeDragAction(none, Event::Press, EDGE_NONE, true, false), Action::Pass);
	EXPECT_EQ(ComputeDragAction(none, Event::Press, EDGE_ALL, true, true), Action::Pass);
	EXPECT_EQ(ComputeDragAction(Held(EDGE_ALL), Event::Press, EDGE_LEFT, true, false), Action::Begin);
}

TEST(WindowDrag, WithNothingHeldEveryMessagePasses)
{
	const Drag none;
	for (Event e : { Event::Other, Event::Move, Event::Release, Event::Lost, Event::Escape })
		EXPECT_EQ(ComputeDragAction(none, e, EDGE_NONE, true, false), Action::Pass);
}

TEST(WindowDrag, AHeldDragFollowsUntilItEnds)
{
	const Drag d = Held(EDGE_ALL);
	EXPECT_EQ(ComputeDragAction(d, Event::Move, EDGE_NONE, true, false), Action::Follow);
	EXPECT_EQ(ComputeDragAction(d, Event::Release, EDGE_NONE, false, false), Action::Finish);
	EXPECT_EQ(ComputeDragAction(d, Event::Escape, EDGE_NONE, true, false), Action::Revert);
	EXPECT_EQ(ComputeDragAction(d, Event::Lost, EDGE_NONE, true, false), Action::Abandon);
	EXPECT_EQ(ComputeDragAction(d, Event::Other, EDGE_NONE, true, false), Action::Pass);
}

TEST(WindowDrag, AMissedReleaseDropsTheWindow)
{
	EXPECT_EQ(ComputeDragAction(Held(EDGE_ALL), Event::Move, EDGE_NONE, false, false), Action::Drop);
}

TEST(WindowDrag, GoingFullscreenMidDragDropsIt)
{
	const Drag d = Held(EDGE_ALL);
	EXPECT_EQ(ComputeDragAction(d, Event::Move, EDGE_NONE, true, true), Action::Drop);
	EXPECT_EQ(ComputeDragAction(d, Event::Release, EDGE_NONE, false, true), Action::Drop);
	EXPECT_EQ(ComputeDragAction(d, Event::Escape, EDGE_NONE, true, true), Action::Drop);
	EXPECT_EQ(ComputeDragAction(d, Event::Lost, EDGE_NONE, true, true), Action::Abandon);
}

TEST(WindowDrag, TheTitleBarCarriesTheWholeWindow)
{
	EXPECT_EQ(Dragged(EDGE_ALL, 40, 30), (Rect{ 140, 230, 940, 730 }));
	EXPECT_EQ(Dragged(EDGE_ALL, -300, -50), (Rect{ -200, 150, 600, 650 }));
}

TEST(WindowDrag, APlainClickLeavesEvenAWindowPartlyOffTheScreen)
{
	Drag d = Held(EDGE_ALL, { 500, 1060 });
	d.start = { 100, 1050, 900, 1550 };
	EXPECT_EQ(ComputeDraggedRect(d, d.grab, WORK, LEAST), d.start);
	d.start = { 100, -20, 900, 480 };
	EXPECT_EQ(ComputeDraggedRect(d, d.grab, WORK, LEAST), d.start);
}

TEST(WindowDrag, AMovedWindowKeepsItsTitleBarReachable)
{
	// [Kaori-Chani] Grabbed 10 pixels down its title bar, so the pointer at the top edge would put it 10 above the screen.
	EXPECT_EQ(Dragged(EDGE_ALL, 0, -210), (Rect{ 100, 0, 900, 500 }));
	// [Kaori-Chani] The pointer on the taskbar counts as the free area's last row, and past a side as its last column.
	EXPECT_EQ(Dragged(EDGE_ALL, 0, 860), (Rect{ 100, 1029, 900, 1529 }));
	EXPECT_EQ(Dragged(EDGE_ALL, 2000, 0), (Rect{ 1519, 200, 2319, 700 }));
	EXPECT_EQ(Dragged(EDGE_ALL, -900, 0), (Rect{ -400, 200, 400, 700 }));
}

TEST(WindowDrag, AnotherScreensFreeAreaIsTheOneThatCounts)
{
	const Rect left = { -1280, 40, 0, 1024 };
	EXPECT_EQ(ComputeDraggedRect(Held(EDGE_ALL), { -700, 45 }, left, LEAST), (Rect{ -1100, 40, -300, 540 }));
}

TEST(WindowDrag, AnEdgeMovesAlone)
{
	EXPECT_EQ(Dragged(EDGE_LEFT, 40, 30), (Rect{ 140, 200, 900, 700 }));
	EXPECT_EQ(Dragged(EDGE_RIGHT, 40, 30), (Rect{ 100, 200, 940, 700 }));
	EXPECT_EQ(Dragged(EDGE_TOP, 40, 30), (Rect{ 100, 230, 900, 700 }));
	EXPECT_EQ(Dragged(EDGE_BOTTOM, 40, 30), (Rect{ 100, 200, 900, 730 }));
	EXPECT_EQ(Dragged(EDGE_BOTTOM | EDGE_RIGHT, -60, -40), (Rect{ 100, 200, 840, 660 }));
	EXPECT_EQ(Dragged(EDGE_TOP | EDGE_LEFT, -60, -40), (Rect{ 40, 160, 900, 700 }));
}

TEST(WindowDrag, SizingStopsAtTheLeastSizeWithTheOtherEdgeStill)
{
	EXPECT_EQ(Dragged(EDGE_TOP | EDGE_LEFT, 5000, 5000), (Rect{ 564, 461, 900, 700 }));
	EXPECT_EQ(Dragged(EDGE_BOTTOM | EDGE_RIGHT, -5000, -5000), (Rect{ 100, 200, 436, 439 }));
}

TEST(WindowDrag, SizingUpwardStopsAtTheTopOfTheScreen)
{
	EXPECT_EQ(Dragged(EDGE_TOP, 0, -400), (Rect{ 100, 0, 900, 700 }));
}

} // namespace
