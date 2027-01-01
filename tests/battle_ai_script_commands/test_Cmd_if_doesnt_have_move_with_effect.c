#include "test.h"

static void Run(u8 battler, u8 effect)
{
    Script(0x42);
    Byte(battler);
    Byte(effect);
    Pointer(gJumpTarget);
    RUN(Cmd_if_doesnt_have_move_with_effect);
}

TEST("jumps if the user has no move with the effect")
{
    SetUpSingleBattle();
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_TOXIC);
    Run(AI_USER, EFFECT_TOXIC);
    ASSERT_CONTINUED();
    Run(AI_USER, EFFECT_SLEEP);
    ASSERT_JUMPED();
    Run(AI_USER_PARTNER, EFFECT_TOXIC);
    ASSERT_CONTINUED();
}

TEST("empty move slots don't count, although they have the effect of a normal hit")
{
    SetUpSingleBattle();
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_TOXIC, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    Run(AI_USER, EFFECT_HIT);
    ASSERT_JUMPED();
}

TEST("known bug: for the target, never jumps")
{
    SetUpSingleBattle();
    Run(AI_TARGET, EFFECT_TOXIC);
    ASSERT_CONTINUED();
    BATTLE_HISTORY->usedMoves[0].moves[0] = MOVE_TOXIC;
    Run(AI_TARGET, EFFECT_TOXIC);
    ASSERT_CONTINUED();
    Run(AI_TARGET_PARTNER, EFFECT_SLEEP);
    ASSERT_CONTINUED();
}

TEST("with an unknown argument, doesn't move on, which would hang the game")
{
    SetUpSingleBattle();
    Run(4, EFFECT_HIT);
    ASSERT_STAYED();
}
