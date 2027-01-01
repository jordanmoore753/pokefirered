/* No AI script uses this command, probably because it's broken. */
#include "test.h"

#define PLAYER_PARTY 0
#define OPPONENT_PARTY 1

static const u8 sSecondTarget[] = {0x5A};

/* The bug makes the command read a pointer that is 10 bytes further on. */
static void Run(u8 party, u32 status)
{
    Script(0x35);
    Byte(party);
    Word(status);
    Pointer(gJumpTarget);
    Byte(0);
    Byte(0);
    Word(0);
    Pointer(sSecondTarget);
    RUN(Cmd_if_status_not_in_party);
}

TEST("jumps if nobody in the party has the status")
{
    SetUpSingleBattle();
    Run(OPPONENT_PARTY, STATUS1_BURN);
    ASSERT_JUMPED();
    SetPartyStatus(&gPlayerParty[0], STATUS1_BURN);
    Run(OPPONENT_PARTY, STATUS1_BURN);
    ASSERT_JUMPED();
}

TEST("known bug: if somebody has the status, jumps to whatever address is 10 bytes further on")
{
    SetUpSingleBattle();
    SetPartyStatus(&gEnemyParty[0], STATUS1_BURN);
    Run(OPPONENT_PARTY, STATUS1_BURN);
    ASSERT(sAIScriptPtr == sSecondTarget);

    SetPartyStatus(&gPlayerParty[0], STATUS1_POISON);
    Run(PLAYER_PARTY, STATUS1_POISON);
    ASSERT(sAIScriptPtr == sSecondTarget);
}

TEST("ignores fainted Pokemon")
{
    SetUpSingleBattle();
    SetPartyStatus(&gEnemyParty[0], STATUS1_BURN);
    SetPartyHp(&gEnemyParty[0], 0);
    Run(OPPONENT_PARTY, STATUS1_BURN);
    ASSERT_JUMPED();
}

TEST("looks at the whole party, up to the last slot")
{
    SetUpSingleBattle();
    SetOpponentMon(5, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetPartyStatus(&gEnemyParty[5], STATUS1_BURN);
    Run(OPPONENT_PARTY, STATUS1_BURN);
    ASSERT(sAIScriptPtr == sSecondTarget);
}
