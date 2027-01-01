#include "test.h"

static void Run(u32 result)
{
    RESULT = result;
    Script(0x26);
    Byte(100);
    Pointer(gJumpTarget);
    RUN(Cmd_if_equal_);
}

TEST("jumps if the last result is equal to the value")
{
    SetUpSingleBattle();
    Run(99);
    ASSERT_CONTINUED();
    Run(100);
    ASSERT_JUMPED();
    Run(101);
    ASSERT_CONTINUED();
}

TEST("compares the whole result, even if it doesn't fit in a byte")
{
    SetUpSingleBattle();
    Run(0x100 + 100);
    ASSERT_CONTINUED();
}
