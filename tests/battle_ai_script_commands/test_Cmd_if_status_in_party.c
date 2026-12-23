#include "test.h"

#define PLAYER_PARTY 0
#define OPPONENT_PARTY 1

static void Run(u8 party, u32 status)
{
    Script(0x34);
    Byte(party);
    Word(status);
    Pointer(gJumpTarget);
    RUN(Cmd_if_status_in_party);
}

TEST("jumps if anyone in the opponent's party has the status")
{
    SetUpSingleBattle();
    SetOpponentMon(5, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    Run(OPPONENT_PARTY, STATUS1_BURN);
    ASSERT_CONTINUED();
    SetPartyStatus(&gEnemyParty[5], STATUS1_BURN);
    Run(OPPONENT_PARTY, STATUS1_BURN);
    ASSERT_JUMPED();
    Run(OPPONENT_PARTY, STATUS1_PARALYSIS);
    ASSERT_CONTINUED();
}

TEST("can check the player's party instead")
{
    SetUpSingleBattle();
    SetPartyStatus(&gPlayerParty[0], STATUS1_POISON);
    Run(PLAYER_PARTY, STATUS1_POISON);
    ASSERT_JUMPED();
    Run(OPPONENT_PARTY, STATUS1_POISON);
    ASSERT_CONTINUED();
}

TEST("needs an exact match, so STATUS1_SLEEP only finds Pokemon with seven turns of sleep left")
{
    SetUpSingleBattle();
    SetPartyStatus(&gEnemyParty[0], STATUS1_SLEEP_TURN(3));
    Run(OPPONENT_PARTY, STATUS1_SLEEP);
    ASSERT_CONTINUED();
    Run(OPPONENT_PARTY, STATUS1_SLEEP_TURN(3));
    ASSERT_JUMPED();
}

TEST("ignores empty slots and fainted Pokemon")
{
    SetUpSingleBattle();
    SetPartyStatus(&gEnemyParty[0], STATUS1_BURN);
    Run(OPPONENT_PARTY, 0); /* empty slots have no status */
    ASSERT_CONTINUED();
    SetPartyHp(&gEnemyParty[0], 0);
    Run(OPPONENT_PARTY, STATUS1_BURN);
    ASSERT_CONTINUED();
}
