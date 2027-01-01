#include "test.h"

TEST("jumps, without remembering where it came from")
{
    SetUpSingleBattle();
    Script(0x59);
    Pointer(gJumpTarget);
    RUN(Cmd_goto);
    ASSERT_JUMPED();
    ASSERT_EQ(gBattleResources->AI_ScriptsStack->size, 0);
}
