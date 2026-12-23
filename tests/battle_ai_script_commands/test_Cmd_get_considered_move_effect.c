#include "test.h"

static void Run(u16 move)
{
    AI_THINKING_STRUCT->moveConsidered = move;
    RESULT = 0xFFFFFFFF;
    Script(0x2E);
    RUN(Cmd_get_considered_move_effect);
    ASSERT_CONTINUED();
}

TEST("gives the effect of the considered move")
{
    SetUpSingleBattle();
    Run(MOVE_THUNDER_PUNCH);
    ASSERT_EQ(RESULT, EFFECT_PARALYZE_HIT);
    Run(MOVE_TOXIC);
    ASSERT_EQ(RESULT, EFFECT_TOXIC);
}
