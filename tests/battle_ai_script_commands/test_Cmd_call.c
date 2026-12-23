/* Also covers AIStackPushVar, which is only used here. */
#include "test.h"

void AIStackPushVar(const u8 *var);

TEST("jumps, and remembers the next command so that the script can return to it")
{
    SetUpSingleBattle();
    Script(0x58);
    Pointer(gJumpTarget);
    RUN(Cmd_call);
    ASSERT_JUMPED();
    ASSERT_EQ(gBattleResources->AI_ScriptsStack->size, 1);
    ASSERT(gBattleResources->AI_ScriptsStack->ptr[0] == ScriptEnd());
}

TEST("calls can be nested")
{
    SetUpSingleBattle();
    AIStackPushVar(gJumpTarget);
    Script(0x58);
    Pointer(gJumpTarget);
    RUN(Cmd_call);
    ASSERT_EQ(gBattleResources->AI_ScriptsStack->size, 2);
    ASSERT(gBattleResources->AI_ScriptsStack->ptr[0] == gJumpTarget);
    ASSERT(gBattleResources->AI_ScriptsStack->ptr[1] == ScriptEnd());
}

TEST("AIStackPushVar: adds to the end of the stack")
{
    SetUpSingleBattle();
    AIStackPushVar(gJumpTarget);
    AIStackPushVar(ScriptStart());
    ASSERT_EQ(gBattleResources->AI_ScriptsStack->size, 2);
    ASSERT(gBattleResources->AI_ScriptsStack->ptr[0] == gJumpTarget);
    ASSERT(gBattleResources->AI_ScriptsStack->ptr[1] == ScriptStart());
}
