#include "test.h"

TEST("finds the battler at a position")
{
    SetUpDoubleBattle();
    gBattlerPositions[0] = B_POSITION_OPPONENT_RIGHT;
    gBattlerPositions[3] = B_POSITION_PLAYER_LEFT;
    ASSERT_EQ(GetBattlerAtPosition(B_POSITION_PLAYER_LEFT), 3);
    ASSERT_EQ(GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT), 1);
    ASSERT_EQ(GetBattlerAtPosition(B_POSITION_PLAYER_RIGHT), 2);
    ASSERT_EQ(GetBattlerAtPosition(B_POSITION_OPPONENT_RIGHT), 0);
}

TEST("gives the number of battlers if nobody is there")
{
    SetUpSingleBattle();
    ASSERT_EQ(GetBattlerAtPosition(B_POSITION_OPPONENT_RIGHT), 2);
}
