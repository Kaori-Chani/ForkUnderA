# missilerun: a player's missile over the tics its shooter was behind

Covers: src/zandronum/src/features/net-snapshot/missilerun.h, src/zandronum/src/features/net-snapshot/missilerun.cpp

## Responsibility

A level-3 player fires at the others where their screen draws them, some tics behind the server. A
hitscan shot is traced there (`UNLAGGED_Reconcile`); a missile is to be run through those tics as it
is fired, with each player where they were drawn, and to fly on in the present from there.

`sv_unlaggedmissiles` is the most tics that may be, up to 34 (`UNLAGGEDTICS` less one), and 0 for
none, which it is by default. `ShotRuns` answers for a missile fired now, by the setting and the
flags below, and `ShotRunsOn` whether past its death. Nothing asks them yet.

## Options for a modder

An action function's flags say how the missile it fires is to be run, by a `ShotOptions` that lasts
until it returns:

| Function | Not run at all | Run on past its death |
|---|---|---|
| `A_SpawnProjectile`, `A_CustomMissile` | `CMF_NOUNLAGGED` 4096 | `CMF_UNLAGDEATH` 512 |
| `A_FireProjectile`, `A_FireCustomMissile` | `FPF_NOUNLAGGED` 8 | `FPF_UNLAGDEATH` 16 |
| `A_SpawnItemEx` | SXF_NOUNLAGGED 1 << 29 | SXF_UNLAGDEATH 1 << 30 |
| `A_ThrowGrenade`, whose `flags` is its sixth argument | `TGR_NOUNLAGGED` 1 | `TGR_UNLAGDEATH` 2 |

The names are Q-Zandronum's. The values are its own where they are free here: its `CMF_NOUNLAGGED`
is `CMF_BADPITCH`'s, and its two `SXF_` ones are UZDoom's.
