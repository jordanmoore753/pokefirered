#include "test.h"

static void Run(u8 battler, u8 stat, u8 stage)
{
    Script(0x3A);
    Byte(battler);
    Byte(stat);
    Byte(stage);
    Pointer(gJumpTarget);
    RUN(Cmd_if_stat_level_more_than);
}

TEST("jumps if the user's stat stage is above the value")
{
    SetUpSingleBattle();
    gBattleMons[OPPONENT].statStages[STAT_SPEED] = 7;
    Run(AI_USER, STAT_SPEED, 8);
    ASSERT_CONTINUED();
    Run(AI_USER, STAT_SPEED, 7);
    ASSERT_CONTINUED();
    Run(AI_USER, STAT_SPEED, 6);
    ASSERT_JUMPED();
}

TEST("looks at the requested stat")
{
    SetUpSingleBattle();
    gBattleMons[OPPONENT].statStages[STAT_ATK] = MIN_STAT_STAGE;
    gBattleMons[OPPONENT].statStages[STAT_EVASION] = MAX_STAT_STAGE;
    Run(AI_USER, STAT_ATK, DEFAULT_STAT_STAGE);
    ASSERT_CONTINUED();
    Run(AI_USER, STAT_DEF, DEFAULT_STAT_STAGE);
    ASSERT_CONTINUED();
    Run(AI_USER, STAT_EVASION, DEFAULT_STAT_STAGE);
    ASSERT_JUMPED();
}

TEST("can check the target instead")
{
    SetUpSingleBattle();
    gBattleMons[PLAYER].statStages[STAT_ATK] = 3;
    Run(AI_TARGET, STAT_ATK, 4);
    ASSERT_CONTINUED();
    Run(AI_TARGET, STAT_ATK, 3);
    ASSERT_CONTINUED();
    Run(AI_TARGET, STAT_ATK, 2);
    ASSERT_JUMPED();
}
