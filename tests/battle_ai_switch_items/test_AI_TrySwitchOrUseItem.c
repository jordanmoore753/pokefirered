#include "test.h"

static void SetUpPerishSong(void)
{
    SetUpSingleBattle();
    gStatuses3[OPPONENT] = STATUS3_PERISH_SONG;
}

static void GivePotion(void)
{
    BATTLE_HISTORY->trainerItems[0] = ITEM_POTION;
    BATTLE_HISTORY->itemsNo = 1;
    gBattleMons[OPPONENT].hp = 1;
}

TEST("attacks the Pokemon across from it if there's no reason to do anything else")
{
    SetUpSingleBattle();
    AI_TrySwitchOrUseItem();
    ASSERT_EQ(ChosenAction(), B_ACTION_USE_MOVE);
    ASSERT_EQ(ChosenActionParam(), PLAYER << 8);
    ASSERT_EQ(gBattleStruct->monToSwitchIntoId[OPPONENT], PARTY_SIZE);

    SetUpDoubleBattle();
    gActiveBattler = OPPONENT_2;
    AI_TrySwitchOrUseItem();
    ASSERT_EQ(ChosenAction(), B_ACTION_USE_MOVE);
    ASSERT_EQ(ChosenActionParam(), PLAYER_2 << 8);
}

TEST("outside of trainer battles, always attacks")
{
    SetUpPerishSong();
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    GivePotion();
    gBattleTypeFlags = 0;
    AI_TrySwitchOrUseItem();
    ASSERT_EQ(ChosenAction(), B_ACTION_USE_MOVE);
}

TEST("switches to the specific Pokemon that ShouldSwitch chose")
{
    SetUpSingleBattle();
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(3, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gLastLandedMoves[OPPONENT] = MOVE_EMBER;
    SeedRandom1(2, 1);
    AI_TrySwitchOrUseItem();
    ASSERT_SWITCHES_TO(3);
    ASSERT_EQ(gBattleStruct->monToSwitchIntoId[OPPONENT], 3);
}

TEST("otherwise switches to the most suitable Pokemon")
{
    SetUpPerishSong();
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_PERSIAN, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    AI_TrySwitchOrUseItem();
    ASSERT_SWITCHES_TO(2);
    ASSERT_EQ(gBattleStruct->monToSwitchIntoId[OPPONENT], 2);
}

TEST("if no Pokemon is suitable, switches to the first one that hasn't fainted")
{
    /* Without any moves, a Pokemon is never considered suitable. */
    SetUpPerishSong();
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_NONE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetPartyHp(&gEnemyParty[1], 0);
    SetOpponentMon(2, SPECIES_PERSIAN, 50, MOVE_NONE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(3, SPECIES_PERSIAN, 50, MOVE_NONE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    AI_TrySwitchOrUseItem();
    ASSERT_SWITCHES_TO(2);
}

TEST("known bug: if no Pokemon is suitable, it can choose an egg")
{
    SetUpPerishSong();
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_NONE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    MakeEgg(&gEnemyParty[1]);
    SetOpponentMon(2, SPECIES_PERSIAN, 50, MOVE_NONE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    AI_TrySwitchOrUseItem();
    ASSERT_SWITCHES_TO(1);
}

TEST("in doubles, doesn't pick the partner or the Pokemon the partner is switching to")
{
    SetUpDoubleBattle();
    gStatuses3[OPPONENT] = STATUS3_PERISH_SONG;
    SetOpponentMon(2, SPECIES_PERSIAN, 50, MOVE_NONE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(3, SPECIES_PERSIAN, 50, MOVE_NONE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattleStruct->monToSwitchIntoId[OPPONENT_2] = 2;
    AI_TrySwitchOrUseItem();
    ASSERT_SWITCHES_TO(3);
    ASSERT_EQ(gBattleStruct->monToSwitchIntoId[OPPONENT], 3);
    ASSERT_EQ(gBattleStruct->monToSwitchIntoId[OPPONENT_2], 2);
}

TEST("uses an item if it isn't switching")
{
    SetUpSingleBattle();
    GivePotion();
    AI_TrySwitchOrUseItem();
    ASSERT_EQ(ChosenAction(), B_ACTION_USE_ITEM);
    ASSERT_EQ(gBattleStruct->chosenItem[0], ITEM_POTION);
}

TEST("prefers switching to using an item")
{
    SetUpPerishSong();
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    GivePotion();
    AI_TrySwitchOrUseItem();
    ASSERT_SWITCHES_TO(1);
    ASSERT_EQ(BATTLE_HISTORY->trainerItems[0], ITEM_POTION);
}

TEST("if no Pokemon is suitable, looks up to the last slot")
{
    SetUpPerishSong();
    SetOpponentMon(5, SPECIES_PERSIAN, 50, MOVE_NONE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    AI_TrySwitchOrUseItem();
    ASSERT_SWITCHES_TO(5);
}

TEST("in singles, isn't confused by leftover data from a double battle")
{
    SetUpPerishSong();
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_NONE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattlerPartyIndexes[PLAYER_2] = 1; /* leftover */
    AI_TrySwitchOrUseItem();
    ASSERT_SWITCHES_TO(1);
}
