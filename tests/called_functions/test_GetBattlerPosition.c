#include "test.h"

TEST("gives the position of a battler")
{
    SetUpDoubleBattle();
    gBattlerPositions[1] = B_POSITION_PLAYER_RIGHT;
    ASSERT_EQ(GetBattlerPosition(0), B_POSITION_PLAYER_LEFT);
    ASSERT_EQ(GetBattlerPosition(1), B_POSITION_PLAYER_RIGHT);
}
