#include "test.h"

static void Run(u8 battler, u32 status)
{
    Script(0x0D);
    Byte(battler);
    Word(status);
    Pointer(gJumpTarget);
    RUN(Cmd_if_status3);
}

TEST("jumps if the user has the status")
{
    SetUpSingleBattle();
    gStatuses3[OPPONENT] = STATUS3_LEECHSEED;
    Run(AI_USER, STATUS3_LEECHSEED);
    ASSERT_JUMPED();
    Run(AI_USER, STATUS3_TRACE);
    ASSERT_CONTINUED();
    gStatuses3[OPPONENT] = 0;
    Run(AI_USER, STATUS3_LEECHSEED);
    ASSERT_CONTINUED();
}

TEST("when given several statuses, any one of them counts")
{
    SetUpSingleBattle();
    gStatuses3[OPPONENT] = STATUS3_TRACE;
    Run(AI_USER, STATUS3_LEECHSEED | STATUS3_TRACE);
    ASSERT_JUMPED();
}

TEST("can check the target instead")
{
    SetUpSingleBattle();
    gStatuses3[OPPONENT] = STATUS3_LEECHSEED;
    Run(AI_TARGET, STATUS3_LEECHSEED);
    ASSERT_CONTINUED();
    gStatuses3[PLAYER] = STATUS3_LEECHSEED;
    gStatuses3[OPPONENT] = 0;
    Run(AI_TARGET, STATUS3_LEECHSEED);
    ASSERT_JUMPED();
}
