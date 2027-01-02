// [Kaori-Chani] Tests for joincheck_compute: what a join waiting on its files' digests does next.
#include <gtest/gtest.h>

#include "features/server-browser/computation/joincheck_compute.h"

using zx::ComputeJoinCheckStep;
using zx::JoinCheckStep;

namespace {

TEST(JoinCheck, AsksAnIdleWorkerAndWaitsForABusyOne)
{
	EXPECT_EQ(JoinCheckStep::Ask, ComputeJoinCheckStep(false, false, false));
	EXPECT_EQ(JoinCheckStep::Wait, ComputeJoinCheckStep(false, false, true));
}

TEST(JoinCheck, JoinsOnTheAnswerWhateverTheWorkerDoesNext)
{
	EXPECT_EQ(JoinCheckStep::Join, ComputeJoinCheckStep(false, true, false));
	EXPECT_EQ(JoinCheckStep::Join, ComputeJoinCheckStep(false, true, true));
}

TEST(JoinCheck, ARestartOntoSomethingElseDropsIt)
{
	// [Kaori-Chani] Statics outlive a restart, so a join left waiting would pull the player out of the game they started instead.
	for (bool answered : { false, true })
		for (bool running : { false, true })
			EXPECT_EQ(JoinCheckStep::Drop, ComputeJoinCheckStep(true, answered, running));
}

} // namespace
