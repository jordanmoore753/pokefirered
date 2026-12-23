#include "test.h"

TEST("gives the side a battler is on, going by its position")
{
    SetUpDoubleBattle();
    ASSERT_EQ(GetBattlerSide(PLAYER), B_SIDE_PLAYER);
    ASSERT_EQ(GetBattlerSide(OPPONENT), B_SIDE_OPPONENT);
    ASSERT_EQ(GetBattlerSide(PLAYER_2), B_SIDE_PLAYER);
    ASSERT_EQ(GetBattlerSide(OPPONENT_2), B_SIDE_OPPONENT);
    gBattlerPositions[0] = B_POSITION_OPPONENT_LEFT;
    ASSERT_EQ(GetBattlerSide(0), B_SIDE_OPPONENT);
}
