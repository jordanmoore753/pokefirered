#include "test.h"

TEST("gives the considered move")
{
    SetUpSingleBattle();
    AI_THINKING_STRUCT->moveConsidered = MOVE_WILL_O_WISP; /* doesn't fit in a byte */
    Script(0x2D);
    RUN(Cmd_get_considered_move);
    ASSERT_EQ(RESULT, MOVE_WILL_O_WISP);
    ASSERT_CONTINUED();
}
