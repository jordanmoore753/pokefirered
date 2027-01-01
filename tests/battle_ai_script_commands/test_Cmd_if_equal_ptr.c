#include "test.h"

static const u8 sValue = 100;

static void Run(u32 result)
{
    RESULT = result;
    Script(0x17);
    Pointer(&sValue);
    Pointer(gJumpTarget);
    RUN(Cmd_if_equal_ptr);
}

TEST("jumps if the last result is equal to the value pointed to")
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
