#include "test.h"

static void Run(u16 move)
{
    RESULT = move;
    Script(0x4F);
    RUN(Cmd_get_move_power_from_result);
    ASSERT_CONTINUED();
}

TEST("gives the power of the move in the last result")
{
    SetUpSingleBattle();
    Run(MOVE_THUNDERBOLT);
    ASSERT_EQ(RESULT, 95);
    Run(MOVE_GROWL);
    ASSERT_EQ(RESULT, 0);
}
