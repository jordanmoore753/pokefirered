#include "test.h"

#define DISABLED 0
#define ENCORED 1

static void Run(u8 battler, u8 which)
{
    Script(0x43);
    Byte(battler);
    Byte(which);
    Pointer(gJumpTarget);
    RUN(Cmd_if_any_move_disabled_or_encored);
}

TEST("jumps if one of the battler's moves is disabled")
{
    SetUpSingleBattle();
    gDisableStructs[OPPONENT].disabledMove = MOVE_SURF;
    Run(AI_USER, DISABLED);
    ASSERT_JUMPED();
    Run(AI_USER, ENCORED);
    ASSERT_CONTINUED();
    Run(AI_TARGET, DISABLED);
    ASSERT_CONTINUED();
}

TEST("jumps if the battler is locked into a move by Encore")
{
    SetUpSingleBattle();
    gDisableStructs[PLAYER].encoredMove = MOVE_SURF;
    Run(AI_TARGET, ENCORED);
    ASSERT_JUMPED();
    Run(AI_TARGET, DISABLED);
    ASSERT_CONTINUED();
    Run(AI_USER, ENCORED);
    ASSERT_CONTINUED();
}

TEST("carries on if the argument is unknown")
{
    SetUpSingleBattle();
    gDisableStructs[OPPONENT].disabledMove = MOVE_SURF;
    gDisableStructs[OPPONENT].encoredMove = MOVE_SURF;
    Run(AI_USER, 2);
    ASSERT_CONTINUED();
}
