#include "test.h"

bool8 FindMonWithFlagsAndSuperEffective(u8 flags, u8 moduloPercent);

/* The opponent was just hit by the player's Snorlax, which is weak to Fighting. */
static void SetUp(u16 lastLandedMove)
{
    SetUpSingleBattle();
    gLastLandedMoves[OPPONENT] = lastLandedMove;
    gLastHitBy[OPPONENT] = PLAYER;
}

TEST("finds a Pokemon that is immune to the move and has a super effective one")
{
    SetUp(MOVE_EARTHQUAKE);
    SetOpponentMon(1, SPECIES_BRELOOM, 50, MOVE_MACH_PUNCH, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_PIDGEOT, 50, MOVE_TACKLE, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE);

    ASSERT_EQ(FindMonWithFlagsAndSuperEffective(MOVE_RESULT_DOESNT_AFFECT_FOE, 1), TRUE);
    ASSERT_SWITCHES_TO(2);
}

TEST("finds a Pokemon that resists the move and has a super effective one")
{
    SetUp(MOVE_EARTHQUAKE);
    SetOpponentMon(1, SPECIES_PIDGEOT, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_BRELOOM, 50, MOVE_MACH_PUNCH, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    ASSERT_EQ(FindMonWithFlagsAndSuperEffective(MOVE_RESULT_NOT_VERY_EFFECTIVE, 1), TRUE);
    ASSERT_SWITCHES_TO(2);
}

TEST("takes immunity through Levitate into account")
{
    /* Claydol is Ground/Psychic, so it's Levitate that protects it. */
    SetUp(MOVE_EARTHQUAKE);
    SetOpponentMon(1, SPECIES_CLAYDOL, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    ASSERT_EQ(FindMonWithFlagsAndSuperEffective(MOVE_RESULT_DOESNT_AFFECT_FOE, 1), TRUE);
    ASSERT_SWITCHES_TO(1);
}

TEST("uses the second ability of Pokemon that have it")
{
    /* With only one ability, a Pokemon flagged as having its second has none at all. */
    SetUp(MOVE_EARTHQUAKE);
    SetOpponentMonAbility2(1, SPECIES_CLAYDOL, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    ASSERT_EQ(FindMonWithFlagsAndSuperEffective(MOVE_RESULT_DOESNT_AFFECT_FOE, 1), FALSE);
}

TEST("each super effective move has a 1 in moduloPercent chance")
{
    SetUp(MOVE_EARTHQUAKE);
    SetOpponentMon(1, SPECIES_PIDGEOT, 50, MOVE_BRICK_BREAK, MOVE_MACH_PUNCH, MOVE_NONE, MOVE_NONE);

    SeedRandom2(3, 1, 3, 0);
    ASSERT_EQ(FindMonWithFlagsAndSuperEffective(MOVE_RESULT_DOESNT_AFFECT_FOE, 3), TRUE);
    ASSERT_RANDOM_CALLS(2);
    SeedRandom2(3, 1, 3, 2);
    ASSERT_EQ(FindMonWithFlagsAndSuperEffective(MOVE_RESULT_DOESNT_AFFECT_FOE, 3), FALSE);
    ASSERT_RANDOM_CALLS(2);
}

TEST("needs a super effective move, not just an immunity")
{
    SetUp(MOVE_EARTHQUAKE);
    SetOpponentMon(1, SPECIES_PIDGEOT, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    ASSERT_EQ(FindMonWithFlagsAndSuperEffective(MOVE_RESULT_DOESNT_AFFECT_FOE, 1), FALSE);
    ASSERT_NO_ACTION();
}

TEST("does nothing if it wasn't hit by a damaging move")
{
    static const u16 moves[] = {MOVE_NONE, 0xFFFF, MOVE_SAND_ATTACK};
    u32 i;

    SetUp(MOVE_NONE);
    SetOpponentMon(1, SPECIES_PIDGEOT, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    for (i = 0; i < ARRAY_COUNT(moves); i++)
    {
        gLastLandedMoves[OPPONENT] = moves[i];
        ASSERT_EQ(FindMonWithFlagsAndSuperEffective(0xFF, 1), FALSE);
    }
    CASE("the attacker is unknown");
    gLastLandedMoves[OPPONENT] = MOVE_EARTHQUAKE;
    gLastHitBy[OPPONENT] = 0xFF;
    ASSERT_EQ(FindMonWithFlagsAndSuperEffective(0xFF, 1), FALSE);
}

TEST("ignores fainted Pokemon, eggs, the active one, and one about to switch in")
{
    SetUp(MOVE_EARTHQUAKE);
    SetOpponentMon(0, SPECIES_PIDGEOT, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(1, SPECIES_PIDGEOT, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetPartyHp(&gEnemyParty[1], 0);
    SetOpponentMon(2, SPECIES_PIDGEOT, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    MakeEgg(&gEnemyParty[2]);
    SetOpponentMon(3, SPECIES_PIDGEOT, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattleStruct->monToSwitchIntoId[OPPONENT] = 3;

    ASSERT_EQ(FindMonWithFlagsAndSuperEffective(MOVE_RESULT_DOESNT_AFFECT_FOE, 1), FALSE);
}

TEST("in doubles, ignores the partner unless it is absent")
{
    SetUpDoubleBattle();
    gLastLandedMoves[OPPONENT] = MOVE_EARTHQUAKE;
    gLastHitBy[OPPONENT] = PLAYER;
    SetOpponentMon(1, SPECIES_PIDGEOT, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    ASSERT_EQ(FindMonWithFlagsAndSuperEffective(MOVE_RESULT_DOESNT_AFFECT_FOE, 1), FALSE);
    gAbsentBattlerFlags = gBitTable[OPPONENT_2];
    ASSERT_EQ(FindMonWithFlagsAndSuperEffective(MOVE_RESULT_DOESNT_AFFECT_FOE, 1), TRUE);
    ASSERT_SWITCHES_TO(1);
}

TEST("in doubles, compares against the Pokemon that attacked")
{
    SetUpDoubleBattle();
    SetPlayerMon(1, SPECIES_VAPOREON, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_PIDGEOT, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gLastLandedMoves[OPPONENT] = MOVE_EARTHQUAKE;

    gLastHitBy[OPPONENT] = PLAYER_2;
    ASSERT_EQ(FindMonWithFlagsAndSuperEffective(MOVE_RESULT_DOESNT_AFFECT_FOE, 1), FALSE);
    gLastHitBy[OPPONENT] = PLAYER;
    ASSERT_EQ(FindMonWithFlagsAndSuperEffective(MOVE_RESULT_DOESNT_AFFECT_FOE, 1), TRUE);
}

TEST("known bug: after one unsuitable candidate, skips the slot number the attacker has in the player's party")
{
    SetUp(MOVE_EARTHQUAKE);
    SetOpponentMon(3, SPECIES_PIDGEOT, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattlerPartyIndexes[PLAYER] = 3;

    ASSERT_EQ(FindMonWithFlagsAndSuperEffective(MOVE_RESULT_DOESNT_AFFECT_FOE, 1), TRUE);
    ASSERT_SWITCHES_TO(3);

    SetOpponentMon(1, SPECIES_PIDGEOT, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(FindMonWithFlagsAndSuperEffective(MOVE_RESULT_DOESNT_AFFECT_FOE, 1), FALSE);
}

TEST("looks at the whole party, and at all four moves")
{
    SetUp(MOVE_EARTHQUAKE);
    SetOpponentMon(5, SPECIES_PIDGEOT, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_BRICK_BREAK);
    ASSERT_EQ(FindMonWithFlagsAndSuperEffective(MOVE_RESULT_DOESNT_AFFECT_FOE, 1), TRUE);
    ASSERT_SWITCHES_TO(5);
}

TEST("in singles, isn't confused by leftover data from a double battle")
{
    SetUp(MOVE_EARTHQUAKE);
    SetOpponentMon(1, SPECIES_PIDGEOT, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattlerPartyIndexes[PLAYER_2] = 1; /* leftover, as is the next line */
    gBattleStruct->monToSwitchIntoId[PLAYER_2] = 1;
    ASSERT_EQ(FindMonWithFlagsAndSuperEffective(MOVE_RESULT_DOESNT_AFFECT_FOE, 1), TRUE);
}
