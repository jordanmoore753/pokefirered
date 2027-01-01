#include "test.h"

static void Run(u16 consideredMove, u8 effect)
{
    AI_THINKING_STRUCT->moveConsidered = consideredMove;
    Script(0x38);
    Byte(effect);
    Pointer(gJumpTarget);
    RUN(Cmd_if_not_effect);
}

TEST("jumps if the considered move doesn't have the effect")
{
    SetUpSingleBattle();
    Run(MOVE_TOXIC, EFFECT_TOXIC);
    ASSERT_CONTINUED();
    Run(MOVE_TOXIC, EFFECT_SLEEP);
    ASSERT_JUMPED();
    Run(MOVE_TACKLE, EFFECT_HIT);
    ASSERT_CONTINUED();
}
