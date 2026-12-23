#include "test.h"

static const u8 sList[] = {10, 0, 200, 0xFF, 77, 0xFF};
static const u8 sEmptyList[] = {0xFF};

static void Run(u32 result, const u8 *list)
{
    RESULT = result;
    Script(0x1B);
    Pointer(list);
    Pointer(gJumpTarget);
    RUN(Cmd_if_in_bytes);
}

TEST("jumps if the last result is in the list")
{
    SetUpSingleBattle();
    Run(10, sList);
    ASSERT_JUMPED();
    Run(0, sList);
    ASSERT_JUMPED();
    Run(200, sList);
    ASSERT_JUMPED();
    Run(11, sList);
    ASSERT_CONTINUED();
}

TEST("stops at the end marker")
{
    SetUpSingleBattle();
    Run(77, sList);
    ASSERT_CONTINUED();
    Run(0xFF, sList);
    ASSERT_CONTINUED();
    Run(0, sEmptyList);
    ASSERT_CONTINUED();
}
