/* Also covers AIStackPop, which is only used here. */
#include "test.h"

bool8 AIStackPop(void);

TEST("returns from a call")
{
    SetUpSingleBattle();
    gBattleResources->AI_ScriptsStack->ptr[0] = gJumpTarget;
    gBattleResources->AI_ScriptsStack->size = 1;
    Script(0x5A);
    RUN(Cmd_end);
    ASSERT_JUMPED();
    ASSERT_EQ(gBattleResources->AI_ScriptsStack->size, 0);
    ASSERT_EQ(AI_THINKING_STRUCT->aiAction, 0);
}

TEST("outside of a call, finishes the script")
{
    SetUpSingleBattle();
    AI_THINKING_STRUCT->aiAction = 0x10; /* unrelated flags are kept */
    Script(0x5A);
    RUN(Cmd_end);
    ASSERT_EQ(AI_THINKING_STRUCT->aiAction, 0x11);
}

TEST("AIStackPop: takes the newest entry, and reports when there are none left")
{
    static const u8 other[] = {0};

    SetUpSingleBattle();
    gBattleResources->AI_ScriptsStack->ptr[0] = other;
    gBattleResources->AI_ScriptsStack->ptr[1] = gJumpTarget;
    gBattleResources->AI_ScriptsStack->size = 2;
    ASSERT_EQ(AIStackPop(), TRUE);
    ASSERT(sAIScriptPtr == gJumpTarget);
    ASSERT_EQ(AIStackPop(), TRUE);
    ASSERT(sAIScriptPtr == other);
    ASSERT_EQ(AIStackPop(), FALSE);
    ASSERT(sAIScriptPtr == other);
}
