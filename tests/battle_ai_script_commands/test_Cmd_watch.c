#include "test.h"

TEST("ends the script with the decision to watch, and skips the remaining moves")
{
    SetUpSingleBattle();
    AI_THINKING_STRUCT->aiAction = 0x10; /* unrelated flags are kept */
    Script(0x47);
    RUN(Cmd_watch);
    /* done | watch | do not attack */
    ASSERT_EQ(AI_THINKING_STRUCT->aiAction, 0x10 | 0x01 | 0x04 | 0x08);
    ASSERT_STAYED();
}
