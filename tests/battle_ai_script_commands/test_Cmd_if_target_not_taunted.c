#include "test.h"

static void Run(void)
{
    Script(0x5D);
    Pointer(gJumpTarget);
    RUN(Cmd_if_target_not_taunted);
}

TEST("jumps if the target isn't taunted")
{
    SetUpSingleBattle();
    gDisableStructs[PLAYER].tauntTimer = 1;
    Run();
    ASSERT_CONTINUED();
    gDisableStructs[PLAYER].tauntTimer = 0;
    gDisableStructs[OPPONENT].tauntTimer = 2; /* the user doesn't matter */
    Run();
    ASSERT_JUMPED();
}
