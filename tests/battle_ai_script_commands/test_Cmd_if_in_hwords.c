#include "test.h"

static const u16 sList[] = {10, 0, 300, 0xFFFF, 77, 0xFFFF};
static const u16 sEmptyList[] = {0xFFFF};

static void Run(u32 result, const u16 *list)
{
    RESULT = result;
    Script(0x1D);
    Pointer(list);
    Pointer(gJumpTarget);
    RUN(Cmd_if_in_hwords);
}

TEST("jumps if the last result is in the list")
{
    SetUpSingleBattle();
    Run(10, sList);
    ASSERT_JUMPED();
    Run(0, sList);
    ASSERT_JUMPED();
    Run(300, sList);
    ASSERT_JUMPED();
    Run(11, sList);
    ASSERT_CONTINUED();
}

TEST("stops at the end marker")
{
    SetUpSingleBattle();
    Run(77, sList);
    ASSERT_CONTINUED();
    Run(0xFFFF, sList);
    ASSERT_CONTINUED();
    Run(0, sEmptyList);
    ASSERT_CONTINUED();
}
