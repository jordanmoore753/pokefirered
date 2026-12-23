#include "test.h"

#define DISABLED 0
#define ENCORED 1

static void Run(u8 which)
{
    Script(0x44);
    Byte(which);
    Pointer(gJumpTarget);
    RUN(Cmd_if_curr_move_disabled_or_encored);
}

TEST("jumps if the considered move is the disabled or encored one")
{
    SetUpSingleBattle();
    gDisableStructs[OPPONENT].disabledMove = MOVE_SURF;
    gDisableStructs[OPPONENT].encoredMove = MOVE_REST;

    AI_THINKING_STRUCT->moveConsidered = MOVE_SURF;
    Run(DISABLED);
    ASSERT_JUMPED();
    Run(ENCORED);
    ASSERT_CONTINUED();

    AI_THINKING_STRUCT->moveConsidered = MOVE_REST;
    Run(DISABLED);
    ASSERT_CONTINUED();
    Run(ENCORED);
    ASSERT_JUMPED();
}

TEST("checks the active battler, not the one whose move is being considered")
{
    SetUpDoubleBattle();
    gBattlerAttacker = OPPONENT;
    gActiveBattler = OPPONENT_2;
    gDisableStructs[OPPONENT_2].disabledMove = MOVE_SURF;
    AI_THINKING_STRUCT->moveConsidered = MOVE_SURF;
    Run(DISABLED);
    ASSERT_JUMPED();
}

TEST("carries on if the argument is unknown")
{
    SetUpSingleBattle();
    AI_THINKING_STRUCT->moveConsidered = MOVE_SURF;
    gDisableStructs[OPPONENT].disabledMove = MOVE_SURF;
    gDisableStructs[OPPONENT].encoredMove = MOVE_SURF;
    Run(2);
    ASSERT_CONTINUED();
}
