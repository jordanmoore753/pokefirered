#include "test.h"

static const u8 sValue = 100;

static void Run(u32 result)
{
    RESULT = result;
    Script(0x15);
    Pointer(&sValue);
    Pointer(gJumpTarget);
    RUN(Cmd_if_less_than_ptr);
}

TEST("jumps if the last result is below the value pointed to")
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
