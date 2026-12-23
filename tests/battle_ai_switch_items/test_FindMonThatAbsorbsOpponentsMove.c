#include "test.h"

bool8 FindMonThatAbsorbsOpponentsMove(void);

static void SetUp(u16 lastLandedMove)
{
    SetUpSingleBattle();
    gLastLandedMoves[OPPONENT] = lastLandedMove;
}

TEST("finds the matching ability for Fire, Water and Electric moves")
{
    SetUp(MOVE_EMBER);
    SetOpponentMon(1, SPECIES_VAPOREON, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_JOLTEON, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(3, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    CASE("Fire: Flash Fire");
    SeedRandom1(2, 1);
    ASSERT_EQ(FindMonThatAbsorbsOpponentsMove(), TRUE);
    ASSERT_SWITCHES_TO(3);
    ASSERT_RANDOM_CALLS(1);

    CASE("Water: Water Absorb");
    gLastLandedMoves[OPPONENT] = MOVE_SURF;
    SeedRandom1(2, 1);
    ASSERT_EQ(FindMonThatAbsorbsOpponentsMove(), TRUE);
    ASSERT_SWITCHES_TO(1);

    CASE("Electric: Volt Absorb");
    gLastLandedMoves[OPPONENT] = MOVE_THUNDERBOLT;
    SeedRandom1(2, 1);
    ASSERT_EQ(FindMonThatAbsorbsOpponentsMove(), TRUE);
    ASSERT_SWITCHES_TO(2);
}

TEST("a suitable Pokemon is passed over half of the time")
{
    SetUp(MOVE_EMBER);
    SetOpponentMon(1, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(4, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    SeedRandom2(2, 0, 2, 1);
    ASSERT_EQ(FindMonThatAbsorbsOpponentsMove(), TRUE);
    ASSERT_SWITCHES_TO(4);

    SeedRandom2(2, 0, 2, 0);
    ASSERT_EQ(FindMonThatAbsorbsOpponentsMove(), FALSE);
    ASSERT_RANDOM_CALLS(2);
}

TEST("knows whether a party member has its first or second ability")
{
    /* Growlithe has Intimidate or Flash Fire. */
    SetUp(MOVE_EMBER);
    SetOpponentMon(1, SPECIES_GROWLITHE, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SeedRandom1(2, 1);
    ASSERT_EQ(FindMonThatAbsorbsOpponentsMove(), FALSE);

    SetOpponentMonAbility2(1, SPECIES_GROWLITHE, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SeedRandom1(2, 1);
    ASSERT_EQ(FindMonThatAbsorbsOpponentsMove(), TRUE);
    ASSERT_SWITCHES_TO(1);
}

TEST("does nothing without a landed, damaging move of the right type")
{
    static const u16 moves[] = {MOVE_NONE, 0xFFFF, MOVE_WILL_O_WISP, MOVE_THUNDER_WAVE, MOVE_TACKLE, MOVE_RAZOR_LEAF};
    u32 i;

    SetUp(MOVE_NONE);
    SetOpponentMon(1, SPECIES_VAPOREON, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_JOLTEON, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(3, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    for (i = 0; i < ARRAY_COUNT(moves); i++)
    {
        gLastLandedMoves[OPPONENT] = moves[i];
        SeedRandom1(2, 1);
        ASSERT_EQ(FindMonThatAbsorbsOpponentsMove(), FALSE);
        ASSERT_RANDOM_CALLS(0);
    }
}

TEST("stays in if the active Pokemon already absorbs the move")
{
    SetUp(MOVE_EMBER);
    gBattleMons[OPPONENT].ability = ABILITY_FLASH_FIRE;
    SetOpponentMon(1, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    SeedRandom1(2, 1);
    ASSERT_EQ(FindMonThatAbsorbsOpponentsMove(), FALSE);
}

TEST("with a super effective move of its own, only looks one time in three")
{
    SetUp(MOVE_EMBER);
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(1, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    SeedRandom2(3, 0, 2, 1);
    ASSERT_EQ(FindMonThatAbsorbsOpponentsMove(), TRUE);
    SeedRandom2(3, 1, 2, 1);
    ASSERT_EQ(FindMonThatAbsorbsOpponentsMove(), FALSE);
    ASSERT_RANDOM_CALLS(1);
    SeedRandom2(3, 2, 2, 1);
    ASSERT_EQ(FindMonThatAbsorbsOpponentsMove(), FALSE);
}

TEST("ignores fainted Pokemon, eggs, and one that's already about to switch in")
{
    SetUp(MOVE_EMBER);
    SetOpponentMon(1, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetPartyHp(&gEnemyParty[1], 0);
    SetOpponentMon(2, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    MakeEgg(&gEnemyParty[2]);
    SetOpponentMon(3, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattleStruct->monToSwitchIntoId[OPPONENT] = 3;

    SeedRandom1(2, 1);
    ASSERT_EQ(FindMonThatAbsorbsOpponentsMove(), FALSE);
    ASSERT_RANDOM_CALLS(0);
}

TEST("in doubles, ignores the partner and the Pokemon the partner is switching to")
{
    SetUpDoubleBattle();
    gLastLandedMoves[OPPONENT] = MOVE_EMBER;
    SetOpponentMon(1, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattleStruct->monToSwitchIntoId[OPPONENT_2] = 2;

    SeedRandom1(2, 1);
    ASSERT_EQ(FindMonThatAbsorbsOpponentsMove(), FALSE);
    ASSERT_RANDOM_CALLS(0);
}

TEST("in doubles, an absent partner no longer reserves any slot")
{
    SetUpDoubleBattle();
    gLastLandedMoves[OPPONENT] = MOVE_EMBER;
    SetOpponentMon(2, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattleStruct->monToSwitchIntoId[OPPONENT_2] = 2;
    gAbsentBattlerFlags = gBitTable[OPPONENT_2];

    SeedRandom1(2, 1);
    ASSERT_EQ(FindMonThatAbsorbsOpponentsMove(), TRUE);
    ASSERT_SWITCHES_TO(2);
}

TEST("looks at the whole party, up to the last slot")
{
    SetUp(MOVE_EMBER);
    SetOpponentMon(5, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SeedRandom1(2, 1);
    ASSERT_EQ(FindMonThatAbsorbsOpponentsMove(), TRUE);
    ASSERT_SWITCHES_TO(5);
}

TEST("in singles, isn't confused by leftover data from a double battle")
{
    SetUp(MOVE_EMBER);
    SetOpponentMon(1, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattlerPartyIndexes[PLAYER_2] = 1; /* leftover, as is the next line */
    gBattleStruct->monToSwitchIntoId[PLAYER_2] = 1;
    SeedRandom1(2, 1);
    ASSERT_EQ(FindMonThatAbsorbsOpponentsMove(), TRUE);
}
