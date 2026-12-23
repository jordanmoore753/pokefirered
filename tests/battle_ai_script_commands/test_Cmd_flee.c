#include "test.h"

TEST("ends the script with the decision to flee, and skips the remaining moves")
{
    SetUpSingleBattle();
    AI_THINKING_STRUCT->aiAction = 0x10; /* unrelated flags are kept */
    Script(0x45);
    RUN(Cmd_flee);
    /* done | flee | do not attack */
    ASSERT_EQ(AI_THINKING_STRUCT->aiAction, 0x10 | 0x01 | 0x02 | 0x08);
    ASSERT_STAYED();
}
