#include "test.h"

static void Run(u8 battler, u32 status)
{
    Script(0x0E);
    Byte(battler);
    Word(status);
    Pointer(gJumpTarget);
    RUN(Cmd_if_not_status3);
}

TEST("jumps if the user doesn't have the status")
{
    SetUpSingleBattle();
    gStatuses3[OPPONENT] = STATUS3_LEECHSEED;
    Run(AI_USER, STATUS3_LEECHSEED);
    ASSERT_CONTINUED();
    Run(AI_USER, STATUS3_TRACE);
    ASSERT_JUMPED();
    gStatuses3[OPPONENT] = 0;
    Run(AI_USER, STATUS3_LEECHSEED);
    ASSERT_JUMPED();
}

TEST("when given several statuses, any one of them counts")
{
    SetUpSingleBattle();
    gStatuses3[OPPONENT] = STATUS3_TRACE;
    Run(AI_USER, STATUS3_LEECHSEED | STATUS3_TRACE);
    ASSERT_CONTINUED();
}

TEST("can check the target instead")
{
    SetUpSingleBattle();
    gStatuses3[OPPONENT] = STATUS3_LEECHSEED;
    Run(AI_TARGET, STATUS3_LEECHSEED);
    ASSERT_JUMPED();
    gStatuses3[PLAYER] = STATUS3_LEECHSEED;
    gStatuses3[OPPONENT] = 0;
    Run(AI_TARGET, STATUS3_LEECHSEED);
    ASSERT_CONTINUED();
}
