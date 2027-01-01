#include "test.h"

static void Run(u8 battler)
{
    RESULT = 0xFFFFFFFF;
    Script(0x4B);
    Byte(battler);
    RUN(Cmd_get_stockpile_count);
    ASSERT_CONTINUED();
}

TEST("gives how often the battler used Stockpile")
{
    SetUpSingleBattle();
    gDisableStructs[OPPONENT].stockpileCounter = 3;
    gDisableStructs[PLAYER].stockpileCounter = 1;
    Run(AI_USER);
    ASSERT_EQ(RESULT, 3);
    Run(AI_TARGET);
    ASSERT_EQ(RESULT, 1);
}
