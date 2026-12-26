// SPDX-License-Identifier: GPL-3.0-or-later
//-----------------------------------------------------------------------------
//
// Copyright (C) 2026 Kaori Ishida
//
// Filename: missilerun.h
//
// Description: A level-3 player's missile run through the tics its shooter was behind,
// with the other players where the shooter's screen had them (sv_unlaggedmissiles).
//
//-----------------------------------------------------------------------------

#ifndef __SNAP_MISSILERUN_H__
#define __SNAP_MISSILERUN_H__

namespace zx { namespace netsnapshot {

// [Kaori-Chani] What an action function's flags ask of the missiles it fires, until it returns:
// no extra tics (_NOUNLAGGED), or to run them on past its death (_UNLAGDEATH).
class ShotOptions
{
public:
	ShotOptions(bool bNoUnlagged, bool bUnlagDeath);
	~ShotOptions();
	ShotOptions(const ShotOptions &) = delete;
	ShotOptions &operator=(const ShotOptions &) = delete;

private:
	const bool	bWasNone, bWasDeath;
};

// [Kaori-Chani] Whether a missile fired now may be run at all, by the setting and those flags, and
// whether on past its death.
bool ShotRuns();
bool ShotRunsOn();

}} // namespace zx::netsnapshot

#endif // __SNAP_MISSILERUN_H__
