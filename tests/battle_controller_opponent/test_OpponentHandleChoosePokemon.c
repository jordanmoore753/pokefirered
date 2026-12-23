/*
 * Runs when the engine asks which Pokemon the opponent sends out: after it chose
 * to switch, and when it needs a replacement, for example because one fainted.
 */
#include "test.h"

void OpponentHandleChoosePokemon(void);

/* The slot that was reported to the battle engine. */
static u8 Choose(void)
{
    gBattleControllerExecFlags = gBitTable[gActiveBattler];
    /* It passes NULL as the party order. The three bytes that are read from there
       are only used in multi and link battles. */
    AllowNullReads(TRUE);
    OpponentHandleChoosePokemon();
    AllowNullReads(FALSE);
    ASSERT_EQ(gBattleBufferB[gActiveBattler][0], CONTROLLER_CHOSENMONRETURNVALUE);
    ASSERT_EQ(gBattleStruct->monToSwitchIntoId[gActiveBattler], gBattleBufferB[gActiveBattler][1]);
    ASSERT_EQ(gBattleControllerExecFlags, 0); /* the engine can carry on */
    return gBattleBufferB[gActiveBattler][1];
}

/* Without any moves, a Pokemon is never considered suitable. */
static void SetUnsuitableMon(u8 slot)
{
    SetOpponentMon(slot, SPECIES_PERSIAN, 50, MOVE_NONE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
}

TEST("sends out the Pokemon that was chosen earlier, then forgets that choice")
{
    SetUpSingleBattle();
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetUnsuitableMon(3);
    AI_SWITCH_TARGET = 3;
    ASSERT_EQ(Choose(), 3);
    ASSERT_EQ(AI_SWITCH_TARGET, PARTY_SIZE);
}

TEST("in doubles, each opponent has its own earlier choice")
{
    SetUpDoubleBattle();
    gBattleStruct->AI_monToSwitchIntoId[0] = 2;
    gBattleStruct->AI_monToSwitchIntoId[1] = 4;
    gActiveBattler = OPPONENT_2;
    ASSERT_EQ(Choose(), 4);
    ASSERT_EQ(gBattleStruct->AI_monToSwitchIntoId[0], 2);
    ASSERT_EQ(gBattleStruct->AI_monToSwitchIntoId[1], PARTY_SIZE);
}

TEST("without an earlier choice, sends out the most suitable Pokemon")
{
    SetUpSingleBattle();
    SetPartyHp(&gEnemyParty[0], 0);
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_PERSIAN, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(Choose(), 2);
}

TEST("if no Pokemon is suitable, sends out the first one that hasn't fainted")
{
    SetUpSingleBattle();
    SetUnsuitableMon(1);
    SetPartyHp(&gEnemyParty[1], 0);
    SetUnsuitableMon(2);
    SetUnsuitableMon(3);
    ASSERT_EQ(Choose(), 2);
}

TEST("if no Pokemon is suitable, looks up to the last slot")
{
    SetUpSingleBattle();
    SetUnsuitableMon(5);
    ASSERT_EQ(Choose(), 5);
}

TEST("reports PARTY_SIZE if there is nobody left")
{
    SetUpSingleBattle();
    ASSERT_EQ(Choose(), PARTY_SIZE);
}

TEST("if no Pokemon is suitable, skips both Pokemon on the field in doubles")
{
    SetUpDoubleBattle();
    SetUnsuitableMon(2);
    ASSERT_EQ(Choose(), 2);

    SetUpDoubleBattle();
    SetUnsuitableMon(2);
    gActiveBattler = OPPONENT_2;
    ASSERT_EQ(Choose(), 2);
}

TEST("in singles, isn't confused by leftover data from a double battle")
{
    SetUpSingleBattle();
    SetUnsuitableMon(1);
    gBattlerPartyIndexes[PLAYER_2] = 1; /* leftover */
    ASSERT_EQ(Choose(), 1);
}

TEST("known bug: if no Pokemon is suitable, it can send out an egg")
{
    SetUpSingleBattle();
    SetUnsuitableMon(1);
    MakeEgg(&gEnemyParty[1]);
    SetUnsuitableMon(2);
    ASSERT_EQ(Choose(), 1);
}

/* AI_TrySwitchOrUseItem has the same fallback, but does check this. */
TEST("known bug: if no Pokemon is suitable, it can choose the one its partner is switching to")
{
    SetUpDoubleBattle();
    SetUnsuitableMon(2);
    SetUnsuitableMon(3);
    gBattleStruct->monToSwitchIntoId[OPPONENT_2] = 2;
    ASSERT_EQ(Choose(), 2);
}
