#include "test.h"

static void Run(u8 battler, u32 status)
{
    Script(0x09);
    Byte(battler);
    Word(status);
    Pointer(gJumpTarget);
    RUN(Cmd_if_status);
}

TEST("jumps if the user has the status")
{
    SetUpSingleBattle();
    gBattleMons[OPPONENT].status1 = STATUS1_BURN;
    Run(AI_USER, STATUS1_BURN);
    ASSERT_JUMPED();
    Run(AI_USER, STATUS1_PARALYSIS);
    ASSERT_CONTINUED();
    gBattleMons[OPPONENT].status1 = 0;
    Run(AI_USER, STATUS1_BURN);
    ASSERT_CONTINUED();
}

TEST("when given several statuses, any one of them counts")
{
    SetUpSingleBattle();
    gBattleMons[OPPONENT].status1 = STATUS1_PARALYSIS;
    Run(AI_USER, STATUS1_BURN | STATUS1_PARALYSIS);
    ASSERT_JUMPED();
}

TEST("can check the target instead")
{
    SetUpSingleBattle();
    gBattleMons[OPPONENT].status1 = STATUS1_BURN;
    Run(AI_TARGET, STATUS1_BURN);
    ASSERT_CONTINUED();
    gBattleMons[PLAYER].status1 = STATUS1_BURN;
    gBattleMons[OPPONENT].status1 = 0;
    Run(AI_TARGET, STATUS1_BURN);
    ASSERT_JUMPED();
}
