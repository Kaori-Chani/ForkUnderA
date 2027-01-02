// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 Kaori Ishida

#include "features/server-browser/computation/joincheck_compute.h"

namespace zx
{

JoinCheckStep ComputeJoinCheckStep(bool restarted, bool answered, bool workerRunning)
{
	if (restarted)
		return JoinCheckStep::Drop;
	if (answered)
		return JoinCheckStep::Join;
	return workerRunning ? JoinCheckStep::Wait : JoinCheckStep::Ask;
}

} // namespace zx
