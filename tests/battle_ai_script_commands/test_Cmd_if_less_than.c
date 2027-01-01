#include "test.h"

static void Run(u32 result)
{
    RESULT = result;
    Script(0x11);
    Byte(100);
    Pointer(gJumpTarget);
    RUN(Cmd_if_less_than);
}

TEST("jumps if the last result is below the value")
{
    SetUpSingleBattle();
    Run(99);
    ASSERT_JUMPED();
    Run(100);
    ASSERT_CONTINUED();
    Run(101);
    ASSERT_CONTINUED();
}

TEST("compares the whole result, even if it doesn't fit in a byte")
{
    SetUpSingleBattle();
    Run(0x100 + 100);
    ASSERT_CONTINUED();
}
