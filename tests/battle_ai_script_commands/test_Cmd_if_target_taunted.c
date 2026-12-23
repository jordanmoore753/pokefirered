#include "test.h"

static void Run(void)
{
    Script(0x5C);
    Pointer(gJumpTarget);
    RUN(Cmd_if_target_taunted);
}

TEST("jumps if the target is taunted")
{
    SetUpSingleBattle();
    gDisableStructs[PLAYER].tauntTimer = 1;
    Run();
    ASSERT_JUMPED();
    gDisableStructs[PLAYER].tauntTimer = 0;
    gDisableStructs[OPPONENT].tauntTimer = 2; /* the user doesn't matter */
    Run();
    ASSERT_CONTINUED();
}
