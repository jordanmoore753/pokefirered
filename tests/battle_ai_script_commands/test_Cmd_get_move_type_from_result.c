#include "test.h"

static void Run(u16 move)
{
    RESULT = move;
    Script(0x4E);
    RUN(Cmd_get_move_type_from_result);
    ASSERT_CONTINUED();
}

TEST("gives the type of the move in the last result")
{
    SetUpSingleBattle();
    Run(MOVE_THUNDERBOLT);
    ASSERT_EQ(RESULT, TYPE_ELECTRIC);
    Run(MOVE_BITE);
    ASSERT_EQ(RESULT, TYPE_DARK);
}
