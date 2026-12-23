#include "test.h"

TEST("writes both values to the active battler's buffer")
{
    SetUpDoubleBattle();
    gActiveBattler = OPPONENT_2;
    BtlController_EmitTwoReturnValues(BUFFER_B, B_ACTION_USE_ITEM, 0x1234);
    ASSERT_EQ(gBattleBufferB[OPPONENT_2][0], CONTROLLER_TWORETURNVALUES);
    ASSERT_EQ(gBattleBufferB[OPPONENT_2][1], B_ACTION_USE_ITEM);
    ASSERT_EQ(gBattleBufferB[OPPONENT_2][2], 0x34);
    ASSERT_EQ(gBattleBufferB[OPPONENT_2][3], 0x12);
    ASSERT_EQ(gBattleBufferB[OPPONENT][0], NO_ACTION);
}

TEST("can write to the other buffer")
{
    SetUpSingleBattle();
    BtlController_EmitTwoReturnValues(BUFFER_A, B_ACTION_SWITCH, 0);
    ASSERT_EQ(gBattleBufferA[OPPONENT][0], CONTROLLER_TWORETURNVALUES);
    ASSERT_EQ(gBattleBufferA[OPPONENT][1], B_ACTION_SWITCH);
    ASSERT_NO_ACTION();
}
