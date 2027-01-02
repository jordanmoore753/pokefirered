#include "test.h"

/*
 * Runs right after the trainer's party is created, before gBattleMons is filled in.
 * Also covers its helpers: ChooseBestLead, FindPlayerLead, ScoreBestMove, ScoreDefense.
 */
void SendBestLeadFirst(void);

#define SPECIES_IN_SLOT(slot) GetMonData(&gEnemyParty[slot], MON_DATA_SPECIES)

/* Sets one Pokemon that knows a single move. */
#define PLAYER_MON(slot, species, move) SetPlayerMon(slot, species, 50, move, MOVE_NONE, MOVE_NONE, MOVE_NONE)
#define OPPONENT_MON(slot, species, move) SetOpponentMon(slot, species, 50, move, MOVE_NONE, MOVE_NONE, MOVE_NONE)

/* gBattleMons is cleared first, because it isn't ready when the game calls this. */
#define ASSERT_LEADS_WITH(species)                          \
{                                                           \
    CpuFill16(0, gBattleMons, sizeof(gBattleMons));         \
    SendBestLeadFirst();                                    \
    ASSERT_EQ(SPECIES_IN_SLOT(0), species);                 \
}

/* Slot 0 is weak to the player. Slot 2 resists it and is super effective. Each test changes one thing. */
static void SetUpBadLead(void)
{
    SetUpSingleBattle();
    PLAYER_MON(0, SPECIES_BLASTOISE, MOVE_SURF);
    OPPONENT_MON(0, SPECIES_CHARIZARD, MOVE_FLAMETHROWER);
    OPPONENT_MON(1, SPECIES_PERSIAN, MOVE_TACKLE);
    OPPONENT_MON(2, SPECIES_VENUSAUR, MOVE_RAZOR_LEAF);
}

/* ---------- swapping ---------- */

TEST("leads with the best matchup and keeps the rest of the party")
{
    SetUpBadLead();
    ASSERT_LEADS_WITH(SPECIES_VENUSAUR);
    ASSERT_EQ(GetMonData(&gEnemyParty[0], MON_DATA_MOVE1), MOVE_RAZOR_LEAF);
    ASSERT_EQ(SPECIES_IN_SLOT(1), SPECIES_PERSIAN);
    ASSERT_EQ(SPECIES_IN_SLOT(2), SPECIES_CHARIZARD);
    ASSERT_EQ(GetMonData(&gEnemyParty[2], MON_DATA_MOVE1), MOVE_FLAMETHROWER);
    ASSERT_EQ(SPECIES_IN_SLOT(3), SPECIES_NONE);
}

TEST("only swaps in single trainer battles")
{
    static const u32 sExcluded[] =
    {
        0,
        BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE,
        BATTLE_TYPE_TRAINER | BATTLE_TYPE_LINK,
        BATTLE_TYPE_TRAINER | BATTLE_TYPE_BATTLE_TOWER,
        BATTLE_TYPE_TRAINER | BATTLE_TYPE_EREADER_TRAINER,
        BATTLE_TYPE_TRAINER | BATTLE_TYPE_TRAINER_TOWER,
    };
    u32 i;

    SetUpBadLead();
    for (i = 0; i < ARRAY_COUNT(sExcluded); i++)
    {
        gBattleTypeFlags = sExcluded[i];
        ASSERT_LEADS_WITH(SPECIES_CHARIZARD);
    }
    gBattleTypeFlags = BATTLE_TYPE_TRAINER;
    ASSERT_LEADS_WITH(SPECIES_VENUSAUR);
}

/* ---------- keeping the first Pokemon ---------- */

TEST("keeps a first Pokemon that is already good, even if a teammate scores higher")
{
    SetUpBadLead();
    OPPONENT_MON(0, SPECIES_RAICHU, MOVE_THUNDERBOLT);
    ASSERT_LEADS_WITH(SPECIES_RAICHU);
}

TEST("replaces a super effective first Pokemon that is weak to the player")
{
    SetUpBadLead();
    OPPONENT_MON(0, SPECIES_CHARIZARD, MOVE_SOLAR_BEAM);
    ASSERT_LEADS_WITH(SPECIES_VENUSAUR);
}

TEST("keeps the trainer's order on a tie")
{
    SetUpBadLead();
    OPPONENT_MON(0, SPECIES_SNORLAX, MOVE_TACKLE);
    OPPONENT_MON(2, SPECIES_NONE, MOVE_NONE);
    ASSERT_LEADS_WITH(SPECIES_SNORLAX);
}

TEST("keeps the trainer's order when nobody has a good damaging move")
{
    SetUpBadLead();
    OPPONENT_MON(1, SPECIES_PERSIAN, MOVE_GROWL);
    OPPONENT_MON(2, SPECIES_VENUSAUR, MOVE_GROWL);
    ASSERT_LEADS_WITH(SPECIES_CHARIZARD);
}

/* ---------- scoring ---------- */

TEST("rules out a resister with no good damaging move")
{
    SetUpBadLead();
    OPPONENT_MON(2, SPECIES_VENUSAUR, MOVE_GROWL);
    ASSERT_LEADS_WITH(SPECIES_PERSIAN);
}

TEST("finds a super effective move that comes after a neutral one")
{
    SetUpBadLead();
    OPPONENT_MON(1, SPECIES_VAPOREON, MOVE_TACKLE); /* resists, neutral move: 2 */
    SetOpponentMon(2, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_THUNDERBOLT, MOVE_NONE, MOVE_NONE); /* 3 */
    ASSERT_LEADS_WITH(SPECIES_PERSIAN);
}

TEST("checks all of the player's moves for a weakness")
{
    SetUpBadLead();
    SetPlayerMon(0, SPECIES_BLASTOISE, 50, MOVE_SURF, MOVE_ICE_BEAM, MOVE_NONE, MOVE_NONE);
    OPPONENT_MON(1, SPECIES_RAICHU, MOVE_THUNDERBOLT);
    ASSERT_LEADS_WITH(SPECIES_RAICHU);
}

TEST("ignores player moves that have no PP left")
{
    u8 pp = 0;

    SetUpBadLead();
    SetPlayerMon(0, SPECIES_BLASTOISE, 50, MOVE_SURF, MOVE_ICE_BEAM, MOVE_NONE, MOVE_NONE);
    SetMonData(&gPlayerParty[0], MON_DATA_PP2, &pp);
    OPPONENT_MON(1, SPECIES_RAICHU, MOVE_THUNDERBOLT);
    ASSERT_LEADS_WITH(SPECIES_VENUSAUR);
}

TEST("knows about Levitate on both sides")
{
    SetUpSingleBattle();
    PLAYER_MON(0, SPECIES_SANDSLASH, MOVE_EARTHQUAKE);
    OPPONENT_MON(0, SPECIES_RAICHU, MOVE_TACKLE);
    OPPONENT_MON(1, SPECIES_PERSIAN, MOVE_TACKLE);
    OPPONENT_MON(2, SPECIES_WEEZING, MOVE_SLUDGE);
    OPPONENT_MON(3, SPECIES_GENGAR, MOVE_SHADOW_BALL);
    ASSERT_LEADS_WITH(SPECIES_GENGAR);

    SetUpSingleBattle();
    PLAYER_MON(0, SPECIES_WEEZING, MOVE_TACKLE);
    OPPONENT_MON(0, SPECIES_SANDSLASH, MOVE_EARTHQUAKE);
    OPPONENT_MON(1, SPECIES_PERSIAN, MOVE_TACKLE);
    ASSERT_LEADS_WITH(SPECIES_PERSIAN);
}

/* ---------- finding the player's lead ---------- */

TEST("compares against the player's first healthy Pokemon")
{
    SetUpBadLead();
    PLAYER_MON(0, SPECIES_BLASTOISE, MOVE_SURF);
    SetPartyHp(&gPlayerParty[0], 0);
    PLAYER_MON(1, SPECIES_BLASTOISE, MOVE_SURF);
    MakeEgg(&gPlayerParty[1]);
    PLAYER_MON(2, SPECIES_VENUSAUR, MOVE_RAZOR_LEAF);

    /* Charizard is a good lead against Venusaur, but not against Blastoise. */
    ASSERT_LEADS_WITH(SPECIES_CHARIZARD);
}

TEST("checks the moves of the player's first healthy Pokemon, not slot 0's")
{
    SetUpSingleBattle();
    PLAYER_MON(0, SPECIES_SNORLAX, MOVE_SURF);
    SetPartyHp(&gPlayerParty[0], 0);
    PLAYER_MON(1, SPECIES_SNORLAX, MOVE_THUNDERBOLT);
    OPPONENT_MON(0, SPECIES_CHARIZARD, MOVE_GROWL);
    OPPONENT_MON(1, SPECIES_VAPOREON, MOVE_SURF); /* resists Surf, weak to Thunderbolt */
    OPPONENT_MON(2, SPECIES_PERSIAN, MOVE_TACKLE);
    ASSERT_LEADS_WITH(SPECIES_PERSIAN);
}

TEST("keeps the trainer's order when the player has no healthy Pokemon")
{
    SetUpBadLead();
    SetPartyHp(&gPlayerParty[0], 0);
    ASSERT_LEADS_WITH(SPECIES_CHARIZARD);
}
