#include "test.h"

bool8 ShouldSwitchIfLosingMatchup(void);

TEST("switches to a teammate that resists the player's best move")
{
    SetUpSingleBattle();

    SetPlayerMon(0, SPECIES_BLASTOISE, 50, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_CHARIZARD, 50, MOVE_FLAMETHROWER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_VENUSAUR, 50, MOVE_RAZOR_LEAF, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    SeedRandom1(100, 15);

    ASSERT_EQ(ShouldSwitchIfLosingMatchup(), TRUE);
    ASSERT_SWITCHES_TO(2);
}

TEST("does not switch to a teammate that resists the player's best move when roll less than 15")
{
    SetUpSingleBattle();

    SetPlayerMon(0, SPECIES_BLASTOISE, 50, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_CHARIZARD, 50, MOVE_FLAMETHROWER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_VENUSAUR, 50, MOVE_RAZOR_LEAF, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    SeedRandom1(100, 14);

    ASSERT_EQ(ShouldSwitchIfLosingMatchup(), FALSE);
    ASSERT_NO_ACTION();
}

/* The battle from the first test, with a roll that switches. Each test below changes one thing. */
static void SetUpLosingMatchup(void)
{
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_BLASTOISE, 50, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_CHARIZARD, 50, MOVE_FLAMETHROWER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_VENUSAUR, 50, MOVE_RAZOR_LEAF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SeedRandom1(100, 15);
}

#define ASSERT_LEAVES_FOR(slot)                         \
{                                                       \
    ASSERT_EQ(ShouldSwitchIfLosingMatchup(), TRUE);     \
    ASSERT_SWITCHES_TO(slot);                           \
}
#define ASSERT_STAYS_IN()                               \
{                                                       \
    ASSERT_EQ(ShouldSwitchIfLosingMatchup(), FALSE);    \
    ASSERT_NO_ACTION();                                 \
}

/* ---------- is the AI losing? ---------- */

TEST("stays in when it is winning")
{
    SetUpLosingMatchup();
    SetPlayerMon(0, SPECIES_CHARIZARD, 50, MOVE_FLAMETHROWER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_BLASTOISE, 50, MOVE_ICE_BEAM, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_VAPOREON, 50, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_STAYS_IN();

    /* It would leave for the same teammate if it was losing. */
    gBattleMons[OPPONENT].species = SPECIES_VENUSAUR;
    gBattleMons[OPPONENT].type1 = TYPE_GRASS;
    gBattleMons[OPPONENT].type2 = TYPE_POISON;
    gBattleMons[OPPONENT].hp = 1;
    ASSERT_LEAVES_FOR(2);
}

TEST("counts hits, so a weaker attack still wins against low HP")
{
    SetUpLosingMatchup();
    gBattleMons[PLAYER].hp = 1;
    ASSERT_STAYS_IN();
}

TEST("stays in on a tie if it is faster")
{
    SetUpLosingMatchup();
    gBattleMons[PLAYER].hp = 1;
    gBattleMons[OPPONENT].hp = 1;
    gBattleMons[PLAYER].speed = 100;
    gBattleMons[OPPONENT].speed = 101;
    ASSERT_STAYS_IN();
}

TEST("leaves on a tie if the player is faster")
{
    SetUpLosingMatchup();
    gBattleMons[PLAYER].hp = 1;
    gBattleMons[OPPONENT].hp = 1;
    gBattleMons[PLAYER].speed = 101;
    gBattleMons[OPPONENT].speed = 100;
    ASSERT_LEAVES_FOR(2);
}

TEST("stays in when neither side can do damage")
{
    SetUpLosingMatchup();
    SetPlayerMon(0, SPECIES_BLASTOISE, 50, MOVE_GROWL, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_CHARIZARD, 50, MOVE_GROWL, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    /* Immune to Normal and Ghost moves, and able to hit back. */
    SetOpponentMon(2, SPECIES_GENGAR, 50, MOVE_THUNDERBOLT, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattleMons[PLAYER].speed = 200;
    gBattleMons[OPPONENT].speed = 100;
    ASSERT_STAYS_IN();
}

TEST("ignores player moves without PP")
{
    SetUpLosingMatchup();
    gBattleMons[PLAYER].pp[0] = 0;
    ASSERT_STAYS_IN();
}

/* ---------- which teammates are good enough? ---------- */

TEST("stays in without a teammate that resists, and doesn't roll")
{
    SetUpLosingMatchup();
    CASE("neutral");
    SetOpponentMon(2, SPECIES_RAICHU, 50, MOVE_THUNDERBOLT, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_STAYS_IN();
    CASE("weak");
    SetOpponentMon(2, SPECIES_GOLEM, 50, MOVE_THUNDER_PUNCH, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_STAYS_IN();
    ASSERT_RANDOM_CALLS(0);
}

TEST("a teammate needs a super effective move")
{
    SetUpLosingMatchup();
    SetOpponentMon(2, SPECIES_VENUSAUR, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_STAYS_IN();
}

TEST("a teammate's super effective move can be in any slot")
{
    SetUpLosingMatchup();
    SetOpponentMon(2, SPECIES_VENUSAUR, 50, MOVE_TACKLE, MOVE_GROWL, MOVE_CUT, MOVE_RAZOR_LEAF);
    ASSERT_LEAVES_FOR(2);
}

TEST("a teammate's super effective move needs PP")
{
    u8 pp = 0;

    SetUpLosingMatchup();
    SetMonData(&gEnemyParty[2], MON_DATA_PP1, &pp);
    ASSERT_STAYS_IN();
}

TEST("a teammate needs at least half of its HP")
{
    u32 half;

    SetUpLosingMatchup();
    half = (GetMonData(&gEnemyParty[2], MON_DATA_MAX_HP) + 1) / 2;
    CASE("just below half");
    SetPartyHp(&gEnemyParty[2], half - 1);
    ASSERT_STAYS_IN();
    CASE("half");
    SetPartyHp(&gEnemyParty[2], half);
    ASSERT_LEAVES_FOR(2);
}

TEST("skips fainted teammates and eggs")
{
    SetUpLosingMatchup();
    CASE("fainted");
    SetPartyHp(&gEnemyParty[2], 0);
    ASSERT_STAYS_IN();
    CASE("egg");
    SetOpponentMon(2, SPECIES_VENUSAUR, 50, MOVE_RAZOR_LEAF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    MakeEgg(&gEnemyParty[2]);
    ASSERT_STAYS_IN();
}

TEST("can go back to party slot 0")
{
    SetUpLosingMatchup();
    gBattlerPartyIndexes[OPPONENT] = 2;
    SetOpponentMon(2, SPECIES_CHARIZARD, 50, MOVE_FLAMETHROWER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_VENUSAUR, 50, MOVE_RAZOR_LEAF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_LEAVES_FOR(0);
}

TEST("prefers an immune teammate to one that resists, in either order")
{
    SetUpLosingMatchup();
    SetPlayerMon(0, SPECIES_RAICHU, 60, MOVE_THUNDERBOLT, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    CASE("resists, then immune");
    SetOpponentMon(1, SPECIES_VENUSAUR, 50, MOVE_EARTHQUAKE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_SANDSLASH, 50, MOVE_EARTHQUAKE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_LEAVES_FOR(2);
    CASE("immune, then resists");
    SetOpponentMon(1, SPECIES_SANDSLASH, 50, MOVE_EARTHQUAKE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_VENUSAUR, 50, MOVE_EARTHQUAKE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SeedRandom1(100, 15);
    ASSERT_LEAVES_FOR(1);
}

TEST("knows that Levitate makes a teammate immune")
{
    SetUpLosingMatchup();
    SetPlayerMon(0, SPECIES_SANDSLASH, 60, MOVE_EARTHQUAKE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    /* Without Levitate, Flygon's Dragon and Ground types would be hit normally. */
    SetOpponentMon(2, SPECIES_FLYGON, 50, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_RAICHU, 50, MOVE_THUNDERBOLT, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_LEAVES_FOR(2);
}

/* ---------- not switching back and forth ---------- */

TEST("stays in if it already resists and can hit back, even though it is losing")
{
    SetUpLosingMatchup();
    SetPlayerMon(0, SPECIES_BLASTOISE, 80, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_VILEPLUME, 30, MOVE_RAZOR_LEAF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_STAYS_IN();
}

TEST("leaves if it resists but can't hit back")
{
    SetUpLosingMatchup();
    SetPlayerMon(0, SPECIES_BLASTOISE, 80, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_VILEPLUME, 30, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_LEAVES_FOR(2);
}

TEST("leaves if it can hit back but doesn't resist")
{
    SetUpLosingMatchup();
    SetPlayerMon(0, SPECIES_BLASTOISE, 80, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_CHARIZARD, 30, MOVE_THUNDER_PUNCH, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_LEAVES_FOR(2);
}

/* ---------- lasting longer than the active Pokemon ---------- */

s32 HitsTeammateSurvives(s32 slot, u32 attacker);
s32 FindStrongestMove(u32 attacker, u32 defender, u16 *bestMove);

/* Sets the active Pokemon's HP so that the player's strongest move KOs it in exactly this many hits. */
static void SetActiveHits(u32 hits)
{
    u16 move;

    gBattleMons[OPPONENT].hp = FindStrongestMove(PLAYER, OPPONENT, &move) * hits;
}

TEST("a teammate that resists has to last longer than the active Pokemon")
{
    u32 hits;

    SetUpLosingMatchup();
    SetOpponentMon(0, SPECIES_CHARIZARD, 50, MOVE_GROWL, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    hits = HitsTeammateSurvives(2, PLAYER);
    CASE("the same");
    SetActiveHits(hits);
    ASSERT_STAYS_IN();
    CASE("1 more");
    SetActiveHits(hits - 1);
    ASSERT_LEAVES_FOR(2);
}

/* ---------- where it applies ---------- */

TEST("does nothing in double battles")
{
    SetUpDoubleBattle();
    SetPlayerMon(0, SPECIES_BLASTOISE, 50, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_CHARIZARD, 50, MOVE_FLAMETHROWER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_VENUSAUR, 50, MOVE_RAZOR_LEAF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SeedRandom1(100, 15);
    ASSERT_STAYS_IN();
}

TEST("ShouldSwitch uses it, even if the active Pokemon has a super effective move")
{
    bool8 ShouldSwitch(void);
    u32 i, switches = 0;

    SetUpLosingMatchup();
    SetOpponentMon(0, SPECIES_CHARIZARD, 50, MOVE_THUNDER_PUNCH, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetPlayerMon(0, SPECIES_BLASTOISE, 80, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    for (i = 0; i < 100; i++)
        switches += ShouldSwitch();
    ASSERT(switches > 50);
    ASSERT_SWITCHES_TO(2);
}

/* ---------- its helpers ---------- */

s32 HitsToKO(s32 dmg, s32 hp);
s32 FindStrongestMove(u32 attacker, u32 defender, u16 *bestMove);

TEST("HitsToKO rounds up, and never divides by 0")
{
    ASSERT_EQ(HitsToKO(60, 100), 2);
    ASSERT_EQ(HitsToKO(60, 60), 1);
    ASSERT_EQ(HitsToKO(40, 100), 3);
    ASSERT_EQ(HitsToKO(60, 30), 1);
    ASSERT_EQ(HitsToKO(0, 100), 255);
}

TEST("FindStrongestMove finds the strongest move in any slot")
{
    static const u16 sMoves[] = {MOVE_SURF, MOVE_TACKLE, MOVE_GROWL, MOVE_WATER_GUN};
    u16 best;
    u32 i;

    SetUpLosingMatchup();
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        SetPlayerMon(0, SPECIES_BLASTOISE, 50, sMoves[i], sMoves[(i + 1) % 4], sMoves[(i + 2) % 4], sMoves[(i + 3) % 4]);
        ASSERT(FindStrongestMove(PLAYER, OPPONENT, &best) > 0);
        ASSERT_EQ(best, MOVE_SURF);
    }
}

TEST("FindStrongestMove takes types into account")
{
    u16 best;

    SetUpLosingMatchup();
    SetPlayerMon(0, SPECIES_SNORLAX, 50, MOVE_FLAMETHROWER, MOVE_WATER_GUN, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_GOLEM, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    FindStrongestMove(PLAYER, OPPONENT, &best);
    ASSERT_EQ(best, MOVE_WATER_GUN);
}

TEST("FindStrongestMove skips moves that can't be used or have no effect")
{
    u16 best;

    SetUpLosingMatchup();
    CASE("no PP");
    SetPlayerMon(0, SPECIES_BLASTOISE, 50, MOVE_SURF, MOVE_TACKLE, MOVE_NONE, MOVE_NONE);
    gBattleMons[PLAYER].pp[0] = 0;
    FindStrongestMove(PLAYER, OPPONENT, &best);
    ASSERT_EQ(best, MOVE_TACKLE);
    CASE("Levitate");
    SetPlayerMon(0, SPECIES_SNORLAX, 50, MOVE_EARTHQUAKE, MOVE_TACKLE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_FLYGON, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    FindStrongestMove(PLAYER, OPPONENT, &best);
    ASSERT_EQ(best, MOVE_TACKLE);
    CASE("nothing usable");
    SetPlayerMon(0, SPECIES_SNORLAX, 50, MOVE_EARTHQUAKE, MOVE_GROWL, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(FindStrongestMove(PLAYER, OPPONENT, &best), 0);
    ASSERT_EQ(best, MOVE_NONE);
}
