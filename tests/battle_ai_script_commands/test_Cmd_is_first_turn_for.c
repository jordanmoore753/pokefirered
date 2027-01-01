#include "test.h"

static void Run(u8 battler)
{
    RESULT = 0xFFFFFFFF;
    Script(0x4A);
    Byte(battler);
    RUN(Cmd_is_first_turn_for);
    ASSERT_CONTINUED();
}

TEST("gives whether it is the battler's first turn")
{
    SetUpSingleBattle();
    gDisableStructs[OPPONENT].isFirstTurn = 2;
    gDisableStructs[PLAYER].isFirstTurn = 0;
    Run(AI_USER);
    ASSERT_EQ(RESULT, 2);
    Run(AI_TARGET);
    ASSERT_EQ(RESULT, 0);
}
