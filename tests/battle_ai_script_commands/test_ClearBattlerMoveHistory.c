/* The game never calls this function. */
#include "test.h"

void ClearBattlerMoveHistory(u8 battlerId);

TEST("forgets the moves of one of the player's Pokemon")
{
    u32 i;

    SetUpDoubleBattle();
    memset(BATTLE_HISTORY->usedMoves, 0xFF, sizeof(BATTLE_HISTORY->usedMoves));
    ClearBattlerMoveHistory(PLAYER_2);
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        ASSERT_EQ(BATTLE_HISTORY->usedMoves[1].moves[i], MOVE_NONE);
        ASSERT_EQ(BATTLE_HISTORY->usedMoves[1].unknown[i], MOVE_NONE);
        ASSERT_EQ(BATTLE_HISTORY->usedMoves[0].moves[i], 0xFFFF);
        ASSERT_EQ(BATTLE_HISTORY->usedMoves[0].unknown[i], 0xFFFF);
    }
}

TEST("keeps the moves of the other one")
{
    SetUpDoubleBattle();
    memset(BATTLE_HISTORY->usedMoves, 0xFF, sizeof(BATTLE_HISTORY->usedMoves));
    ClearBattlerMoveHistory(PLAYER);
    ASSERT_EQ(BATTLE_HISTORY->usedMoves[0].unknown[3], MOVE_NONE);
    ASSERT_EQ(BATTLE_HISTORY->usedMoves[1].moves[0], 0xFFFF);
}
