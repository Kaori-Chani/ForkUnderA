// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 Kaori Ishida
//
// [Kaori-Chani] A join reads the files it names on another thread and waits for the answer without holding the frame.

#ifndef ZX_JOINCHECK_COMPUTE_H
#define ZX_JOINCHECK_COMPUTE_H

namespace zx
{

enum class JoinCheckStep
{
	Ask,	// [Kaori-Chani] hand the files to the worker, for the first time or because its answer was lost
	Wait,	// [Kaori-Chani] it is reading, for us or for a screen that asked first
	Join,	// [Kaori-Chani] every file has its answer
	Drop,	// [Kaori-Chani] the engine restarted onto something else meanwhile
};

// [Kaori-Chani] `answered` is whether our answers came back whole: another screen may cancel the one worker, or start it again before we looked.
JoinCheckStep ComputeJoinCheckStep(bool restarted, bool answered, bool workerRunning);

} // namespace zx

#endif // ZX_JOINCHECK_COMPUTE_H
