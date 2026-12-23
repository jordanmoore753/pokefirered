#include "test.h"

static void Run(u16 userSpeed, u16 targetSpeed, u8 battler)
{
    gBattleMons[OPPONENT].speed = userSpeed;
    gBattleMons[PLAYER].speed = targetSpeed;
    Script(0x29);
    Byte(battler);
    Pointer(gJumpTarget);
    RUN(Cmd_if_would_not_go_first);
}

/* In this command, 0 stands for the user and 1 for the target. */
TEST("jumps if the given side isn't faster")
{
    SetUpSingleBattle();
    Run(100, 50, 0);
    ASSERT_CONTINUED();
    Run(100, 50, 1);
    ASSERT_JUMPED();
    Run(50, 100, 0);
    ASSERT_JUMPED();
    Run(50, 100, 1);
    ASSERT_CONTINUED();
}

TEST("a speed tie is decided at random, and never counts as the target being faster")
{
    SetUpSingleBattle();
    SeedRandom1(2, 0);
    Run(100, 100, 0);
    ASSERT_CONTINUED();
    SeedRandom1(2, 1);
    Run(100, 100, 0);
    ASSERT_JUMPED();
    SeedRandom1(2, 1);
    Run(100, 100, 1);
    ASSERT_JUMPED();
}

TEST("ignores the priority of the moves that were chosen")
{
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_SNORLAX, 50, MOVE_QUICK_ATTACK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gChosenActionByBattler[PLAYER] = B_ACTION_USE_MOVE;
    Run(100, 50, 0);
    ASSERT_CONTINUED();
}
