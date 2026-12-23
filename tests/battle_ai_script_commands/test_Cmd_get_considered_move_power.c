#include "test.h"

static void Run(u16 move)
{
    AI_THINKING_STRUCT->moveConsidered = move;
    RESULT = 0xFFFFFFFF;
    Script(0x23);
    RUN(Cmd_get_considered_move_power);
    ASSERT_CONTINUED();
}

TEST("gives the power of the considered move")
{
    SetUpSingleBattle();
    Run(MOVE_THUNDERBOLT);
    ASSERT_EQ(RESULT, 95);
    Run(MOVE_GROWL);
    ASSERT_EQ(RESULT, 0);
}
