#include "test.h"

#define USER_HIGHER 0
#define USER_LOWER 1
#define SAME 2

static void Run(u8 userLevel, u8 targetLevel, u8 comparison)
{
    gBattleMons[OPPONENT].level = userLevel;
    gBattleMons[PLAYER].level = targetLevel;
    Script(0x5B);
    Byte(comparison);
    Pointer(gJumpTarget);
    RUN(Cmd_if_level_compare);
}

TEST("jumps if the user's level is higher")
{
    SetUpSingleBattle();
    Run(51, 50, USER_HIGHER);
    ASSERT_JUMPED();
    Run(50, 50, USER_HIGHER);
    ASSERT_CONTINUED();
    Run(49, 50, USER_HIGHER);
    ASSERT_CONTINUED();
}

TEST("jumps if the user's level is lower")
{
    SetUpSingleBattle();
    Run(51, 50, USER_LOWER);
    ASSERT_CONTINUED();
    Run(50, 50, USER_LOWER);
    ASSERT_CONTINUED();
    Run(49, 50, USER_LOWER);
    ASSERT_JUMPED();
}

TEST("jumps if the levels are the same")
{
    SetUpSingleBattle();
    Run(51, 50, SAME);
    ASSERT_CONTINUED();
    Run(50, 50, SAME);
    ASSERT_JUMPED();
    Run(49, 50, SAME);
    ASSERT_CONTINUED();
}

TEST("with an unknown argument, doesn't move on, which would hang the game")
{
    SetUpSingleBattle();
    Run(50, 50, 3);
    ASSERT_STAYED();
}
