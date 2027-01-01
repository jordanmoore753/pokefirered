#include "test.h"

static void Run(u16 move1, u16 move2, u16 move3, u16 move4)
{
    SetOpponentMon(0, SPECIES_PERSIAN, 50, move1, move2, move3, move4);
    Script(0x1F);
    Pointer(gJumpTarget);
    RUN(Cmd_if_user_has_attacking_move);
}

TEST("jumps if the user has a move that does damage")
{
    SetUpSingleBattle();
    Run(MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_JUMPED();
    Run(MOVE_GROWL, MOVE_SPLASH, MOVE_NONE, MOVE_SURF);
    ASSERT_JUMPED();
    Run(MOVE_GROWL, MOVE_SPLASH, MOVE_TOXIC, MOVE_REST);
    ASSERT_CONTINUED();
    Run(MOVE_NONE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_CONTINUED();
}

TEST("moves with special damage rules, such as Seismic Toss, count as attacks")
{
    SetUpSingleBattle();
    Run(MOVE_SEISMIC_TOSS, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_JUMPED();
}
