#include "test.h"

static void Run(u16 move)
{
    RESULT = move;
    Script(0x50);
    RUN(Cmd_get_move_effect_from_result);
    ASSERT_CONTINUED();
}

TEST("gives the effect of the move in the last result")
{
    SetUpSingleBattle();
    Run(MOVE_THUNDER_PUNCH);
    ASSERT_EQ(RESULT, EFFECT_PARALYZE_HIT);
    Run(MOVE_TOXIC);
    ASSERT_EQ(RESULT, EFFECT_TOXIC);
}
