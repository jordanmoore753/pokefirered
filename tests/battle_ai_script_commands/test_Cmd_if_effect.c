#include "test.h"

static void Run(u16 consideredMove, u8 effect)
{
    AI_THINKING_STRUCT->moveConsidered = consideredMove;
    Script(0x37);
    Byte(effect);
    Pointer(gJumpTarget);
    RUN(Cmd_if_effect);
}

TEST("jumps if the considered move has the effect")
{
    SetUpSingleBattle();
    Run(MOVE_TOXIC, EFFECT_TOXIC);
    ASSERT_JUMPED();
    Run(MOVE_TOXIC, EFFECT_SLEEP);
    ASSERT_CONTINUED();
    Run(MOVE_TACKLE, EFFECT_HIT);
    ASSERT_JUMPED();
}
