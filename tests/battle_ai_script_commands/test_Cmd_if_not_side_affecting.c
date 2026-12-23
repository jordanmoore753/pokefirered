#include "test.h"

static void Run(u8 battler, u32 status)
{
    Script(0x10);
    Byte(battler);
    Word(status);
    Pointer(gJumpTarget);
    RUN(Cmd_if_not_side_affecting);
}

TEST("jumps if the status is not on the user's side")
{
    SetUpSingleBattle();
    gSideStatuses[B_SIDE_OPPONENT] = SIDE_STATUS_REFLECT;
    Run(AI_USER, SIDE_STATUS_REFLECT);
    ASSERT_CONTINUED();
    Run(AI_USER, SIDE_STATUS_SPIKES);
    ASSERT_JUMPED();
    Run(AI_TARGET, SIDE_STATUS_REFLECT);
    ASSERT_JUMPED();
}

TEST("can check the target's side instead")
{
    SetUpSingleBattle();
    gSideStatuses[B_SIDE_PLAYER] = SIDE_STATUS_SPIKES;
    Run(AI_TARGET, SIDE_STATUS_SPIKES);
    ASSERT_CONTINUED();
    Run(AI_USER, SIDE_STATUS_SPIKES);
    ASSERT_JUMPED();
}

TEST("in doubles, partners share a side")
{
    SetUpDoubleBattle();
    gBattlerAttacker = OPPONENT_2;
    gBattlerTarget = PLAYER_2;
    gSideStatuses[B_SIDE_OPPONENT] = SIDE_STATUS_MIST;
    Run(AI_USER, SIDE_STATUS_MIST);
    ASSERT_CONTINUED();
    Run(AI_TARGET, SIDE_STATUS_MIST);
    ASSERT_JUMPED();
}
