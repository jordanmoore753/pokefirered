#include "test.h"

static void Run(u8 battler, u16 hp, u16 maxHP, u8 percent)
{
    gBattleMons[battler == AI_USER ? gBattlerAttacker : gBattlerTarget].hp = hp;
    gBattleMons[battler == AI_USER ? gBattlerAttacker : gBattlerTarget].maxHP = maxHP;
    Script(0x06);
    Byte(battler);
    Byte(percent);
    Pointer(gJumpTarget);
    RUN(Cmd_if_hp_more_than);
}

TEST("jumps if the user's HP percentage is above the value")
{
    SetUpSingleBattle();
    Run(AI_USER, 98, 200, 50);
    ASSERT_CONTINUED();
    Run(AI_USER, 100, 200, 50);
    ASSERT_CONTINUED();
    Run(AI_USER, 102, 200, 50);
    ASSERT_JUMPED();
}

TEST("rounds the percentage down")
{
    SetUpSingleBattle();
    Run(AI_USER, 99, 200, 50); /* 49.5% */
    ASSERT_CONTINUED();
    Run(AI_USER, 101, 200, 50); /* 50.5% */
    ASSERT_CONTINUED();
}

TEST("can check the target instead")
{
    SetUpSingleBattle();
    gBattleMons[gBattlerAttacker].hp = gBattleMons[gBattlerAttacker].maxHP; /* must not matter */
    Run(AI_TARGET, 10, 200, 50);
    ASSERT_CONTINUED();
    Run(AI_TARGET, 100, 200, 50);
    ASSERT_CONTINUED();
    Run(AI_TARGET, 200, 200, 50);
    ASSERT_JUMPED();
}
