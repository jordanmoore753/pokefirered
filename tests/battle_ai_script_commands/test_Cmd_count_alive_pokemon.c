#include "test.h"

static u32 Count(u8 battler)
{
    RESULT = 99;
    Script(0x2C);
    Byte(battler);
    RUN(Cmd_count_alive_pokemon);
    ASSERT_CONTINUED();
    return RESULT;
}

static void SetUpParties(void)
{
    SetPlayerMon(2, SPECIES_SNORLAX, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(4, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(5, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
}

TEST("counts the Pokemon that are left, apart from the one on the field")
{
    SetUpSingleBattle();
    ASSERT_EQ(Count(AI_USER), 0);
    SetUpParties();
    ASSERT_EQ(Count(AI_USER), 3);
    ASSERT_EQ(Count(AI_TARGET), 1);
}

TEST("doesn't count fainted Pokemon or eggs")
{
    SetUpSingleBattle();
    SetUpParties();
    SetPartyHp(&gEnemyParty[2], 0);
    ASSERT_EQ(Count(AI_USER), 2);
    MakeEgg(&gEnemyParty[4]);
    ASSERT_EQ(Count(AI_USER), 1);
}

TEST("in doubles, also leaves out the partner")
{
    SetUpDoubleBattle();
    SetUpParties();
    ASSERT_EQ(Count(AI_USER), 3);
    ASSERT_EQ(Count(AI_TARGET), 1);
    gBattlerAttacker = OPPONENT_2;
    ASSERT_EQ(Count(AI_USER), 3);
}

TEST("in singles, isn't confused by leftover data from a double battle")
{
    SetUpSingleBattle();
    SetUpParties();
    gBattlerPartyIndexes[PLAYER_2] = 2;
    ASSERT_EQ(Count(AI_USER), 3);
}
