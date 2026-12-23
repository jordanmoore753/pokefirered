#include "test.h"

static void Run(u8 battler)
{
    RESULT = 0xFFFFFFFF;
    Script(0x51);
    Byte(battler);
    RUN(Cmd_get_protect_count);
    ASSERT_CONTINUED();
}

TEST("gives how often in a row the battler protected itself")
{
    SetUpSingleBattle();
    gDisableStructs[OPPONENT].protectUses = 2;
    gDisableStructs[PLAYER].protectUses = 1;
    Run(AI_USER);
    ASSERT_EQ(RESULT, 2);
    Run(AI_TARGET);
    ASSERT_EQ(RESULT, 1);
}
