#include "test.h"

static void Run(u8 battler, u16 move)
{
    Script(0x40);
    Byte(battler);
    Hword(move);
    Pointer(gJumpTarget);
    RUN(Cmd_if_doesnt_have_move);
}

TEST("jumps if the user doesn't know the move")
{
    SetUpSingleBattle();
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_SURF, MOVE_NONE, MOVE_REST);
    Run(AI_USER, MOVE_TACKLE);
    ASSERT_CONTINUED();
    Run(AI_USER, MOVE_REST);
    ASSERT_CONTINUED();
    Run(AI_USER, MOVE_TOXIC);
    ASSERT_JUMPED();
}

TEST("for the target, only knows about moves it has seen")
{
    SetUpSingleBattle(); /* The player's Snorlax knows Tackle. */
    Run(AI_TARGET, MOVE_TACKLE);
    ASSERT_JUMPED();
    BATTLE_HISTORY->usedMoves[0].moves[2] = MOVE_TACKLE;
    Run(AI_TARGET, MOVE_TACKLE);
    ASSERT_CONTINUED();
}

TEST("known bug: asking about the user's partner gives the answer for the user")
{
    SetUpDoubleBattle();
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    Run(AI_USER_PARTNER, MOVE_SURF);
    ASSERT_CONTINUED();
    Run(AI_USER_PARTNER, MOVE_TACKLE);
    ASSERT_JUMPED();
}

TEST("asking about the target's partner gives the answer for the target")
{
    SetUpDoubleBattle();
    BATTLE_HISTORY->usedMoves[0].moves[0] = MOVE_SURF;
    BATTLE_HISTORY->usedMoves[1].moves[0] = MOVE_REST;
    Run(AI_TARGET_PARTNER, MOVE_SURF);
    ASSERT_CONTINUED();
    Run(AI_TARGET_PARTNER, MOVE_REST);
    ASSERT_JUMPED();
}

TEST("in doubles, keeps the player's two Pokemon apart")
{
    SetUpDoubleBattle();
    BATTLE_HISTORY->usedMoves[1].moves[0] = MOVE_REST;
    Run(AI_TARGET, MOVE_REST);
    ASSERT_JUMPED();
    gBattlerTarget = PLAYER_2;
    Run(AI_TARGET, MOVE_REST);
    ASSERT_CONTINUED();
}

TEST("remembers up to eight moves of the target, not four")
{
    SetUpSingleBattle();
    BATTLE_HISTORY->usedMoves[0].unknown[3] = MOVE_SURF;
    Run(AI_TARGET, MOVE_SURF);
    ASSERT_CONTINUED();
}

TEST("with an unknown argument, doesn't move on, which would hang the game")
{
    SetUpSingleBattle();
    Run(4, MOVE_TACKLE);
    ASSERT_STAYED();
}
