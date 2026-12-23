#include "test.h"

bool8 ShouldSwitch(void);

/* The opponent has every reason to switch, and one Pokemon to switch to. */
static void SetUp(void)
{
    SetUpSingleBattle();
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gStatuses3[OPPONENT] = STATUS3_PERISH_SONG;
}

/* The opponent was hit by Earthquake, and has a Pidgeot that can respond well. */
static void SetUpGoodMatchup(void)
{
    SetUpSingleBattle();
    SetOpponentMon(1, SPECIES_PIDGEOT, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gLastLandedMoves[OPPONENT] = MOVE_EARTHQUAKE;
    gLastHitBy[OPPONENT] = PLAYER;
}

TEST("switches because of Perish Song")
{
    SetUp();
    ASSERT_EQ(ShouldSwitch(), TRUE);
    ASSERT_SWITCHES_TO(PARTY_SIZE);
}

TEST("switches because of Wonder Guard")
{
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_SHEDINJA, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(1, SPECIES_NINETALES, 50, MOVE_EMBER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SeedRandom1(3, 0);
    ASSERT_EQ(ShouldSwitch(), TRUE);
    ASSERT_SWITCHES_TO(1);
}

TEST("switches to absorb the opponent's move")
{
    SetUpSingleBattle();
    SetOpponentMon(1, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gLastLandedMoves[OPPONENT] = MOVE_EMBER;
    SeedRandom1(2, 1);
    ASSERT_EQ(ShouldSwitch(), TRUE);
    ASSERT_SWITCHES_TO(1);
}

TEST("switches because of Natural Cure")
{
    SetUpSingleBattle();
    SetOpponentMon(0, SPECIES_CHANSEY, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattleMons[OPPONENT].status1 = STATUS1_SLEEP_TURN(2);
    SeedRandom1(2, 1);
    ASSERT_EQ(ShouldSwitch(), TRUE);
    ASSERT_SWITCHES_TO(PARTY_SIZE);
}

TEST("switches to a Pokemon that is immune, one time in two")
{
    SetUpGoodMatchup();
    SeedRandom1(2, 0);
    ASSERT_EQ(ShouldSwitch(), TRUE);
    ASSERT_SWITCHES_TO(1);
    SeedRandom1(2, 1);
    ASSERT_EQ(ShouldSwitch(), FALSE);
}

TEST("switches to a Pokemon that resists, one time in three")
{
    SetUpGoodMatchup();
    SetOpponentMon(1, SPECIES_BRELOOM, 50, MOVE_MACH_PUNCH, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SeedRandom1(3, 0);
    ASSERT_EQ(ShouldSwitch(), TRUE);
    ASSERT_SWITCHES_TO(1);
    SeedRandom1(3, 1);
    ASSERT_EQ(ShouldSwitch(), FALSE);
    SeedRandom1(3, 2);
    ASSERT_EQ(ShouldSwitch(), FALSE);
}

TEST("won't leave for a better matchup if it has a super effective move")
{
    SetUpGoodMatchup();
    gBattleMons[OPPONENT].moves[0] = MOVE_BRICK_BREAK;
    /* First number: don't give up on absorbing. Second: do notice the move. */
    SeedRandom3(3, 0, 10, 1, 2, 0);
    ASSERT_EQ(ShouldSwitch(), FALSE);
    /* One time in ten it overlooks its own super effective move. */
    SeedRandom3(3, 0, 10, 0, 2, 0);
    ASSERT_EQ(ShouldSwitch(), TRUE);
}

TEST("won't leave for a better matchup if its stats are raised")
{
    SetUpGoodMatchup();
    gBattleMons[OPPONENT].statStages[STAT_ATK] = DEFAULT_STAT_STAGE + 4;
    SeedRandom1(2, 0);
    ASSERT_EQ(ShouldSwitch(), FALSE);
}

TEST("leaves because of Perish Song even if its stats are raised")
{
    SetUp();
    gBattleMons[OPPONENT].statStages[STAT_ATK] = DEFAULT_STAT_STAGE + 4;
    ASSERT_EQ(ShouldSwitch(), TRUE);
}

TEST("stays in without a reason to switch")
{
    SetUp();
    gStatuses3[OPPONENT] = 0;
    ASSERT_EQ(ShouldSwitch(), FALSE);
    ASSERT_NO_ACTION();
}

TEST("can't switch while trapped by a move")
{
    SetUp();
    gBattleMons[OPPONENT].status2 = STATUS2_WRAPPED_TURN(1);
    ASSERT_EQ(ShouldSwitch(), FALSE);
    gBattleMons[OPPONENT].status2 = STATUS2_ESCAPE_PREVENTION;
    ASSERT_EQ(ShouldSwitch(), FALSE);
    gBattleMons[OPPONENT].status2 = 0;
    gStatuses3[OPPONENT] |= STATUS3_ROOTED;
    ASSERT_EQ(ShouldSwitch(), FALSE);
}

TEST("can't switch out against Shadow Tag or Arena Trap")
{
    SetUp();
    gBattleMons[PLAYER].ability = ABILITY_SHADOW_TAG;
    ASSERT_EQ(ShouldSwitch(), FALSE);
    gBattleMons[PLAYER].ability = ABILITY_ARENA_TRAP;
    ASSERT_EQ(ShouldSwitch(), FALSE);
    gBattleMons[PLAYER].ability = ABILITY_NONE;
    gBattleMons[OPPONENT].ability = ABILITY_ARENA_TRAP; /* its own doesn't matter */
    ASSERT_EQ(ShouldSwitch(), TRUE);
}

TEST("known bug: thinks Arena Trap also holds Flying types")
{
    SetUp();
    gBattleMons[OPPONENT].type1 = TYPE_NORMAL;
    gBattleMons[OPPONENT].type2 = TYPE_FLYING;
    gBattleMons[PLAYER].ability = ABILITY_ARENA_TRAP;
    ASSERT_EQ(ShouldSwitch(), FALSE);
}

TEST("Magnet Pull holds Steel types, no matter who has the ability")
{
    SetUp();
    gBattleMons[PLAYER].ability = ABILITY_MAGNET_PULL;
    ASSERT_EQ(ShouldSwitch(), TRUE);
    gBattleMons[OPPONENT].type1 = TYPE_STEEL;
    ASSERT_EQ(ShouldSwitch(), FALSE);
    gBattleMons[OPPONENT].type1 = TYPE_NORMAL;
    gBattleMons[OPPONENT].type2 = TYPE_STEEL;
    ASSERT_EQ(ShouldSwitch(), FALSE);
    gBattleMons[PLAYER].ability = ABILITY_NONE;
    gBattleMons[OPPONENT].ability = ABILITY_MAGNET_PULL;
    ASSERT_EQ(ShouldSwitch(), FALSE);
}

TEST("can't switch without another usable Pokemon")
{
    SetUp();
    SetPartyHp(&gEnemyParty[1], 0);
    ASSERT_EQ(ShouldSwitch(), FALSE);

    SetUp();
    MakeEgg(&gEnemyParty[1]);
    ASSERT_EQ(ShouldSwitch(), FALSE);

    SetUp();
    gBattleStruct->monToSwitchIntoId[OPPONENT] = 1;
    ASSERT_EQ(ShouldSwitch(), FALSE);
}

TEST("in doubles, the partner doesn't count as a Pokemon to switch to")
{
    SetUpDoubleBattle();
    gStatuses3[OPPONENT] = STATUS3_PERISH_SONG;
    ASSERT_EQ(ShouldSwitch(), FALSE);

    SetOpponentMon(2, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(ShouldSwitch(), TRUE);

    CASE("the partner is already switching to it");
    gBattleStruct->monToSwitchIntoId[OPPONENT_2] = 2;
    ASSERT_EQ(ShouldSwitch(), FALSE);

    CASE("the partner is absent, so its plans don't matter");
    gAbsentBattlerFlags = gBitTable[OPPONENT_2];
    ASSERT_EQ(ShouldSwitch(), TRUE);
}

TEST("looks for a Pokemon to switch to up to the last slot")
{
    SetUpSingleBattle();
    gStatuses3[OPPONENT] = STATUS3_PERISH_SONG;
    SetOpponentMon(5, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(ShouldSwitch(), TRUE);
}

TEST("in singles, isn't confused by leftover data from a double battle")
{
    SetUp();
    gBattlerPartyIndexes[PLAYER_2] = 1; /* leftover, as is the next line */
    gBattleStruct->monToSwitchIntoId[PLAYER_2] = 1;
    ASSERT_EQ(ShouldSwitch(), TRUE);
}
