#include "test.h"

TEST("does nothing. It doesn't even move on, so using it in a script would hang the game")
{
    struct AI_ThinkingStruct before;

    SetUpSingleBattle();
    RESULT = 123;
    before = *AI_THINKING_STRUCT;
    Script(0x2A);
    RUN(Cmd_nullsub_2A);
    ASSERT_STAYED();
    ASSERT(MemoryIsEqual(&before, AI_THINKING_STRUCT, sizeof(before)));
    ASSERT_NO_ACTION();
}
