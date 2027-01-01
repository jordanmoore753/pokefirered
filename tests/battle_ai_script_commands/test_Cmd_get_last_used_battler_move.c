#include "test.h"

static void Run(u8 battler)
{
    Script(0x25);
    Byte(battler);
    RUN(Cmd_get_last_used_battler_move);
    ASSERT_CONTINUED();
}

TEST("gives the last move of the user or the target")
{
    SetUpSingleBattle();
    gLastMoves[OPPONENT] = MOVE_SURF;
    gLastMoves[PLAYER] = MOVE_WILL_O_WISP; /* doesn't fit in a byte */
    Run(AI_USER);
    ASSERT_EQ(RESULT, MOVE_SURF);
    Run(AI_TARGET);
    ASSERT_EQ(RESULT, MOVE_WILL_O_WISP);
}
