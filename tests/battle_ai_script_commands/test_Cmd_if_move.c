#include "test.h"

static void Run(u16 consideredMove, u16 move)
{
    AI_THINKING_STRUCT->moveConsidered = consideredMove;
    Script(0x19);
    Hword(move);
    Pointer(gJumpTarget);
    RUN(Cmd_if_move);
}

TEST("jumps if the considered move is the given one")
{
    SetUpSingleBattle();
    Run(MOVE_TACKLE, MOVE_TACKLE);
    ASSERT_JUMPED();
    Run(MOVE_TACKLE, MOVE_SURF);
    ASSERT_CONTINUED();
}

TEST("tells apart moves whose numbers only differ in the high byte")
{
    SetUpSingleBattle();
    Run(MOVE_TACKLE + 0x100, MOVE_TACKLE + 0x100);
    ASSERT_JUMPED();
    Run(MOVE_TACKLE + 0x100, MOVE_TACKLE);
    ASSERT_CONTINUED();
}
