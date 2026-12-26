// SPDX-License-Identifier: GPL-3.0-or-later
//-----------------------------------------------------------------------------
//
// Copyright (C) 2026 Kaori Ishida
//
// Filename: missilerun.cpp
//
// Description: A player's missile run through the tics its shooter was behind
// (missilerun.h).
//
//-----------------------------------------------------------------------------

#include "c_cvars.h"
#include "doomdef.h"
#include "features/net-snapshot/missilerun.h"

// [Kaori-Chani] The most tics a player's missile is run through as it is fired, 0 for none.
CUSTOM_CVAR(Int, sv_unlaggedmissiles, 0, CVAR_SERVERINFO | CVAR_GAMEPLAYSETTING
	| CVAR_NOSETBYACS)
{
	if (self < 0)
		self = 0;
	else if (self > UNLAGGEDTICS - 1)
		self = UNLAGGEDTICS - 1;
}

namespace zx { namespace netsnapshot {

static bool g_shotNone = false;
static bool g_shotDeath = false;

ShotOptions::ShotOptions(bool bNoUnlagged, bool bUnlagDeath)
	: bWasNone(g_shotNone), bWasDeath(g_shotDeath)
{
	g_shotNone = bNoUnlagged;
	g_shotDeath = bUnlagDeath;
}

ShotOptions::~ShotOptions()
{
	g_shotNone = bWasNone;
	g_shotDeath = bWasDeath;
}

bool ShotRuns()
{
	return (sv_unlaggedmissiles > 0) && (g_shotNone == false);
}

bool ShotRunsOn()
{
	return g_shotDeath;
}

}} // namespace zx::netsnapshot
