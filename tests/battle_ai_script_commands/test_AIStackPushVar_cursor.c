/* The game never calls this function. */
#include "test.h"

void AIStackPushVar_cursor(void);

TEST("remembers the current position in the script")
{
    SetUpSingleBattle();
    sAIScriptPtr = gJumpTarget;
    gBattleResources->AI_ScriptsStack->size = 2;
    AIStackPushVar_cursor();
    ASSERT_EQ(gBattleResources->AI_ScriptsStack->size, 3);
    ASSERT(gBattleResources->AI_ScriptsStack->ptr[2] == gJumpTarget);
    ASSERT_JUMPED();
}
