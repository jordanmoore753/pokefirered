#include "test.h"

static void Run(u8 value)
{
    Script(0x03);
    Byte(value);
    Pointer(gJumpTarget);
    RUN(Cmd_if_random_not_equal);
}

TEST("jumps if a random number from 0 to 255 is different from the value")
{
    SetUpSingleBattle();
    SeedRandom1(256, 99);
    Run(100);
    ASSERT_JUMPED();
    SeedRandom1(256, 100);
    Run(100);
    ASSERT_CONTINUED();
    SeedRandom1(256, 101);
    Run(100);
    ASSERT_JUMPED();
    ASSERT_RANDOM_CALLS(1);
}

TEST("handles the ends of the range")
{
    SetUpSingleBattle();
    SeedRandom1(256, 0);
    Run(0);
    ASSERT_CONTINUED();
    SeedRandom1(256, 255);
    Run(255);
    ASSERT_CONTINUED();
}
