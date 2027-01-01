#include "test.h"

static const u8 sList[] = {10, 0, 200, 0xFF, 77, 0xFF};
static const u8 sEmptyList[] = {0xFF};

static void Run(u32 result, const u8 *list)
{
    RESULT = result;
    Script(0x1C);
    Pointer(list);
    Pointer(gJumpTarget);
    RUN(Cmd_if_not_in_bytes);
}

TEST("jumps if the last result is not in the list")
{
    SetUpSingleBattle();
    Run(10, sList);
    ASSERT_CONTINUED();
    Run(0, sList);
    ASSERT_CONTINUED();
    Run(200, sList);
    ASSERT_CONTINUED();
    Run(11, sList);
    ASSERT_JUMPED();
}

TEST("stops at the end marker")
{
    SetUpSingleBattle();
    Run(77, sList);
    ASSERT_JUMPED();
    Run(0xFF, sList);
    ASSERT_JUMPED();
    Run(0, sEmptyList);
    ASSERT_JUMPED();
}
