#include "test.h"

bool8 ShouldSwitchToTank(void);

#define ASSERT_LEAVES_FOR(slot)                         \
{                                                       \
    ASSERT_EQ(ShouldSwitchToTank(), TRUE);              \
    ASSERT_SWITCHES_TO(slot);                           \
}
#define ASSERT_STAYS_IN()                               \
{                                                       \
    ASSERT_EQ(ShouldSwitchToTank(), FALSE);             \
    ASSERT_NO_ACTION();                                 \
}

s32 CalcDamageToTeammate(s32 slot, u32 attacker, u16 move);
s32 HitsTeammateSurvives(s32 slot, u32 attacker);
bool32 HasNeutralOrBetterMove(s32 slot, u32 defender);
s32 FindStrongestMove(u32 attacker, u32 defender, u16 *bestMove);

/* Sets a benched teammate's HP so that the player's move KOs it in exactly this many hits. */
static void SetTeammateHits(u8 slot, u16 move, u32 hits)
{
    SetPartyHp(&gEnemyParty[slot], CalcDamageToTeammate(slot, PLAYER, move) * hits);
}

/* The same for the active Pokemon, against the player's strongest move. */
static void SetActiveHits(u32 hits)
{
    u16 move;

    gBattleMons[OPPONENT].hp = FindStrongestMove(PLAYER, OPPONENT, &move) * hits;
}

/* Persian can't hurt the player and is KO'd in 1 hit. Snorlax resists nothing, but lasts 5. */
static void SetUpTankMatchup(void)
{
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_RATICATE, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_GROWL, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_SNORLAX, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetActiveHits(1);
    SetTeammateHits(2, MOVE_TACKLE, 5);
    SeedRandom1(100, 15);
}

TEST("switches to a tanky teammate that resists nothing")
{
    SetUpTankMatchup();
    ASSERT_LEAVES_FOR(2);
    ASSERT_RANDOM_CALLS(1);
}

TEST("stays in with a tanky teammate when the roll is less than 15")
{
    SetUpTankMatchup();
    SeedRandom1(100, 14);
    ASSERT_STAYS_IN();
    ASSERT_RANDOM_CALLS(1);
}

TEST("a tanky teammate is KO'd in 3 hits or more")
{
    SetUpTankMatchup();
    CASE("2 hits");
    SetTeammateHits(2, MOVE_TACKLE, 2);
    ASSERT_STAYS_IN();
    CASE("3 hits");
    SetTeammateHits(2, MOVE_TACKLE, 3);
    ASSERT_LEAVES_FOR(2);
}

TEST("a tanky teammate lasts at least 2 hits more than the active Pokemon")
{
    SetUpTankMatchup();
    SetActiveHits(3);
    CASE("1 more");
    SetTeammateHits(2, MOVE_TACKLE, 4);
    ASSERT_STAYS_IN();
    CASE("2 more");
    SetTeammateHits(2, MOVE_TACKLE, 5);
    ASSERT_LEAVES_FOR(2);
}

TEST("a tanky teammate has to withstand all of the player's moves")
{
    SetUpTankMatchup();
    /* Thunder Punch is the best move against Gengar, which is immune to Brick Break.
       Against Snorlax it is the other way around. */
    SetPlayerMon(0, SPECIES_MACHAMP, 50, MOVE_THUNDER_PUNCH, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_GENGAR, 50, MOVE_GROWL, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetActiveHits(1);
    SetTeammateHits(2, MOVE_BRICK_BREAK, 2);
    ASSERT(CalcDamageToTeammate(2, PLAYER, MOVE_BRICK_BREAK) > CalcDamageToTeammate(2, PLAYER, MOVE_THUNDER_PUNCH) * 2);
    ASSERT_STAYS_IN();
    CASE("out of PP");
    gBattleMons[PLAYER].pp[1] = 0;
    ASSERT_LEAVES_FOR(2);
}

TEST("a tanky teammate needs a neutral or better move")
{
    u8 pp = 0;

    SetUpTankMatchup();
    SetPlayerMon(0, SPECIES_GOLEM, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetActiveHits(1);
    CASE("not very effective");
    SetOpponentMon(2, SPECIES_SNORLAX, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_STAYS_IN();
    CASE("no effect");
    SetOpponentMon(2, SPECIES_SNORLAX, 50, MOVE_THUNDERBOLT, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_STAYS_IN();
    CASE("status move");
    SetOpponentMon(2, SPECIES_SNORLAX, 50, MOVE_GROWL, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_STAYS_IN();
    CASE("neutral, without PP");
    SetOpponentMon(2, SPECIES_SNORLAX, 50, MOVE_SHADOW_BALL, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetMonData(&gEnemyParty[2], MON_DATA_PP1, &pp);
    ASSERT_STAYS_IN();
    CASE("neutral, in the last slot");
    SetOpponentMon(2, SPECIES_SNORLAX, 50, MOVE_TACKLE, MOVE_GROWL, MOVE_THUNDERBOLT, MOVE_SHADOW_BALL);
    ASSERT_LEAVES_FOR(2);
}

TEST("picks the tanky teammate that lasts longest, in either order")
{
    SetUpTankMatchup();
    SetOpponentMon(3, SPECIES_SNORLAX, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    CASE("the later one");
    SetTeammateHits(2, MOVE_TACKLE, 4);
    SetTeammateHits(3, MOVE_TACKLE, 5);
    ASSERT_LEAVES_FOR(3);
    CASE("the earlier one");
    SetTeammateHits(2, MOVE_TACKLE, 5);
    SetTeammateHits(3, MOVE_TACKLE, 4);
    SeedRandom1(100, 15);
    ASSERT_LEAVES_FOR(2);
}

TEST("skips fainted tanky teammates and eggs")
{
    SetUpTankMatchup();
    CASE("egg");
    MakeEgg(&gEnemyParty[2]);
    ASSERT_STAYS_IN();
    CASE("fainted");
    SetOpponentMon(2, SPECIES_SNORLAX, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetPartyHp(&gEnemyParty[2], 0);
    ASSERT_STAYS_IN();
}

TEST("CalcDamageToTeammate matches the damage the teammate would take on the field")
{
    static const u16 sSpecies[] = {SPECIES_SNORLAX, SPECIES_VENUSAUR, SPECIES_GOLEM, SPECIES_GENGAR, SPECIES_FLYGON, SPECIES_CHARIZARD, SPECIES_SHEDINJA};
    static const u16 sMoves[] = {MOVE_TACKLE, MOVE_SURF, MOVE_EARTHQUAKE, MOVE_FLAMETHROWER, MOVE_ICE_BEAM, MOVE_EXPLOSION};
    u16 best;
    u32 i, j, screens;
    s32 benched;

    SetUpSingleBattle();
    for (screens = 0; screens < 2; screens++)
    {
        gSideStatuses[B_SIDE_OPPONENT] = screens ? SIDE_STATUS_REFLECT | SIDE_STATUS_LIGHTSCREEN : 0;
        for (i = 0; i < ARRAY_COUNT(sSpecies); i++)
        {
            for (j = 0; j < ARRAY_COUNT(sMoves); j++)
            {
                SetPlayerMon(0, SPECIES_BLASTOISE, 50, sMoves[j], MOVE_NONE, MOVE_NONE, MOVE_NONE);
                SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
                SetOpponentMon(2, sSpecies[i], 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
                benched = CalcDamageToTeammate(2, PLAYER, sMoves[j]);
                SetOpponentMon(0, sSpecies[i], 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
                ASSERT_EQ(benched, FindStrongestMove(PLAYER, OPPONENT, &best));
            }
        }
    }
}

TEST("HitsTeammateSurvives is 255 if nothing hurts the teammate")
{
    SetUpTankMatchup();
    SetOpponentMon(2, SPECIES_GENGAR, 50, MOVE_SHADOW_BALL, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(HitsTeammateSurvives(2, PLAYER), 255);
}

TEST("a teammate that resists but has no super effective move can go in as a tank")
{
    SetUpTankMatchup();
    SetPlayerMon(0, SPECIES_BLASTOISE, 50, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_VENUSAUR, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetActiveHits(1);
    ASSERT_LEAVES_FOR(2);
}

TEST("stays in if it isn't losing")
{
    u16 move;

    SetUpTankMatchup();
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetActiveHits(3);
    CASE("winning");
    gBattleMons[PLAYER].hp = FindStrongestMove(OPPONENT, PLAYER, &move) * 2;
    ASSERT_STAYS_IN();
    CASE("losing");
    gBattleMons[PLAYER].hp = FindStrongestMove(OPPONENT, PLAYER, &move) * 4;
    ASSERT_LEAVES_FOR(2);
}

TEST("stays in if it already resists and has a super effective move")
{
    SetUpTankMatchup();
    CASE("super effective");
    SetOpponentMon(0, SPECIES_GOLEM, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetActiveHits(1);
    ASSERT_STAYS_IN();
    CASE("not super effective");
    SetOpponentMon(0, SPECIES_GOLEM, 50, MOVE_GROWL, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetActiveHits(1);
    ASSERT_LEAVES_FOR(2);
}

TEST("does nothing in double battles")
{
    SetUpTankMatchup();
    gBattleTypeFlags |= BATTLE_TYPE_DOUBLE;
    ASSERT_STAYS_IN();
}
