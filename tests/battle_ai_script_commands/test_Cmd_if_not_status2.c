#include "test.h"

static void Run(u8 battler, u32 status)
{
    Script(0x0C);
    Byte(battler);
    Word(status);
    Pointer(gJumpTarget);
    RUN(Cmd_if_not_status2);
}

TEST("jumps if the user doesn't have the status")
{
    SetUpSingleBattle();
    gBattleMons[OPPONENT].status2 = STATUS2_SUBSTITUTE;
    Run(AI_USER, STATUS2_SUBSTITUTE);
    ASSERT_CONTINUED();
    Run(AI_USER, STATUS2_TORMENT);
    ASSERT_JUMPED();
    gBattleMons[OPPONENT].status2 = 0;
    Run(AI_USER, STATUS2_SUBSTITUTE);
    ASSERT_JUMPED();
}

TEST("when given several statuses, any one of them counts")
{
    SetUpSingleBattle();
    gBattleMons[OPPONENT].status2 = STATUS2_TORMENT;
    Run(AI_USER, STATUS2_SUBSTITUTE | STATUS2_TORMENT);
    ASSERT_CONTINUED();
}

TEST("can check the target instead")
{
    SetUpSingleBattle();
    gBattleMons[OPPONENT].status2 = STATUS2_SUBSTITUTE;
    Run(AI_TARGET, STATUS2_SUBSTITUTE);
    ASSERT_JUMPED();
    gBattleMons[PLAYER].status2 = STATUS2_SUBSTITUTE;
    gBattleMons[OPPONENT].status2 = 0;
    Run(AI_TARGET, STATUS2_SUBSTITUTE);
    ASSERT_CONTINUED();
}
