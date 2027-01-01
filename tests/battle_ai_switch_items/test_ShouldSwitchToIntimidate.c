#include "test.h"

bool8 ShouldSwitchToIntimidate(void);
bool32 IsGoodIntimidateTarget(u32 attacker, u16 bestMove);
s32 CalcDamageToTeammate(s32 slot, u32 attacker, u16 move);
s32 FindStrongestMove(u32 attacker, u32 defender, u16 *bestMove);

#define ASSERT_LEAVES_FOR(slot)                         \
{                                                       \
    ASSERT_EQ(ShouldSwitchToIntimidate(), TRUE);        \
    ASSERT_SWITCHES_TO(slot);                           \
}
#define ASSERT_STAYS_IN()                               \
{                                                       \
    ASSERT_EQ(ShouldSwitchToIntimidate(), FALSE);       \
    ASSERT_NO_ACTION();                                 \
}

/* Sets HP so that the strongest move KOs in exactly this many hits. */
static void SetHitsToKO(u32 attacker, u32 defender, u32 hits)
{
    u16 move;

    gBattleMons[defender].hp = FindStrongestMove(attacker, defender, &move) * hits;
}

static void SetTeammateHits(u8 slot, u16 move, u32 hits)
{
    SetPartyHp(&gEnemyParty[slot], CalcDamageToTeammate(slot, PLAYER, move) * hits);
}

/* Raticate attacks physically and KOs Persian in 1 hit. Arcanine has Intimidate and lasts 4. */
static void SetUpIntimidate(void)
{
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_RATICATE, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_GROWL, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_ARCANINE, 50, MOVE_FLAMETHROWER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetHitsToKO(PLAYER, OPPONENT, 1);
    SetTeammateHits(2, MOVE_TACKLE, 4);
    SeedRandom1(100, 15);
}

TEST("switches to a teammate with Intimidate")
{
    SetUpIntimidate();
    ASSERT_LEAVES_FOR(2);
    ASSERT_RANDOM_CALLS(1);
}

TEST("stays in when the roll is less than 15")
{
    SetUpIntimidate();
    SeedRandom1(100, 14);
    ASSERT_STAYS_IN();
    ASSERT_RANDOM_CALLS(1);
}

/* ---------- is the player worth intimidating? ---------- */

TEST("the player's best move has to be physical")
{
    SetUpIntimidate();
    CASE("special");
    ASSERT_EQ(IsGoodIntimidateTarget(PLAYER, MOVE_SURF), FALSE);
    CASE("none");
    ASSERT_EQ(IsGoodIntimidateTarget(PLAYER, MOVE_NONE), FALSE);
    CASE("physical");
    ASSERT_EQ(IsGoodIntimidateTarget(PLAYER, MOVE_TACKLE), TRUE);
}

TEST("the player's attack has to be higher than its special attack")
{
    SetUpIntimidate();
    CASE("equal");
    gBattleMons[PLAYER].spAttack = gBattleMons[PLAYER].attack;
    ASSERT_STAYS_IN();
    CASE("higher");
    gBattleMons[PLAYER].spAttack--;
    ASSERT_LEAVES_FOR(2);
}

TEST("the player's attack can't be lowered already")
{
    SetUpIntimidate();
    CASE("lowered");
    gBattleMons[PLAYER].statStages[STAT_ATK] = DEFAULT_STAT_STAGE - 1;
    ASSERT_STAYS_IN();
    CASE("raised");
    gBattleMons[PLAYER].statStages[STAT_ATK] = DEFAULT_STAT_STAGE + 1;
    ASSERT_EQ(IsGoodIntimidateTarget(PLAYER, MOVE_TACKLE), TRUE);
}

TEST("stays in if Intimidate wouldn't work")
{
    static const u8 sAbilities[] = {ABILITY_CLEAR_BODY, ABILITY_HYPER_CUTTER, ABILITY_WHITE_SMOKE};
    u32 i;

    SetUpIntimidate();
    for (i = 0; i < ARRAY_COUNT(sAbilities); i++)
    {
        gBattleMons[PLAYER].ability = sAbilities[i];
        ASSERT_STAYS_IN();
    }
    gBattleMons[PLAYER].ability = ABILITY_NONE;
    gBattleMons[PLAYER].status2 = STATUS2_SUBSTITUTE;
    CASE("Substitute");
    ASSERT_STAYS_IN();
    gBattleMons[PLAYER].status2 = 0;
    CASE("none of them");
    ASSERT_LEAVES_FOR(2);
}

/* ---------- is there time to switch? ---------- */

TEST("leaves a slow fight even if it isn't losing")
{
    SetUpIntimidate();
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetHitsToKO(PLAYER, OPPONENT, 4);
    CASE("the AI wins in 2 hits");
    SetHitsToKO(OPPONENT, PLAYER, 2);
    ASSERT_STAYS_IN();
    CASE("the AI wins in 3 hits");
    SetHitsToKO(OPPONENT, PLAYER, 3);
    ASSERT_LEAVES_FOR(2);
}

TEST("leaves a short fight if it is losing")
{
    SetUpIntimidate();
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetHitsToKO(PLAYER, OPPONENT, 1);
    SetHitsToKO(OPPONENT, PLAYER, 2);
    ASSERT_LEAVES_FOR(2);
}

TEST("stays in if it already resists and has a super effective move")
{
    SetUpIntimidate();
    CASE("super effective");
    SetOpponentMon(0, SPECIES_GOLEM, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetHitsToKO(PLAYER, OPPONENT, 1);
    ASSERT_STAYS_IN();
    CASE("not super effective");
    SetOpponentMon(0, SPECIES_GOLEM, 50, MOVE_GROWL, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetHitsToKO(PLAYER, OPPONENT, 1);
    ASSERT_LEAVES_FOR(2);
}

TEST("does nothing in double battles")
{
    SetUpIntimidate();
    gBattleTypeFlags |= BATTLE_TYPE_DOUBLE;
    ASSERT_STAYS_IN();
}

/* ---------- which teammates are good enough? ---------- */

TEST("a teammate's other ability doesn't count")
{
    SetUpIntimidate();
    SetOpponentMonAbility2(2, SPECIES_ARCANINE, 50, MOVE_FLAMETHROWER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_STAYS_IN();
}

TEST("a teammate is KO'd in 3 hits or more")
{
    SetUpIntimidate();
    CASE("2 hits");
    SetTeammateHits(2, MOVE_TACKLE, 2);
    ASSERT_STAYS_IN();
    CASE("3 hits");
    SetTeammateHits(2, MOVE_TACKLE, 3);
    ASSERT_LEAVES_FOR(2);
}

TEST("a teammate lasts at least as long as the active Pokemon")
{
    SetUpIntimidate();
    SetHitsToKO(PLAYER, OPPONENT, 4);
    CASE("1 less");
    SetTeammateHits(2, MOVE_TACKLE, 3);
    ASSERT_STAYS_IN();
    CASE("the same");
    SetTeammateHits(2, MOVE_TACKLE, 4);
    ASSERT_LEAVES_FOR(2);
}

TEST("a teammate needs a neutral or better move")
{
    SetUpIntimidate();
    SetOpponentMon(2, SPECIES_ARCANINE, 50, MOVE_SHADOW_BALL, MOVE_GROWL, MOVE_NONE, MOVE_NONE);
    ASSERT_STAYS_IN();
}

TEST("picks the teammate that lasts longest, in either order")
{
    SetUpIntimidate();
    SetOpponentMon(3, SPECIES_ARCANINE, 50, MOVE_FLAMETHROWER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    CASE("the later one");
    SetTeammateHits(3, MOVE_TACKLE, 5);
    ASSERT_LEAVES_FOR(3);
    CASE("the earlier one");
    SetTeammateHits(3, MOVE_TACKLE, 3);
    SeedRandom1(100, 15);
    ASSERT_LEAVES_FOR(2);
}

TEST("skips fainted teammates and eggs")
{
    SetUpIntimidate();
    CASE("egg");
    MakeEgg(&gEnemyParty[2]);
    ASSERT_STAYS_IN();
    CASE("fainted");
    SetOpponentMon(2, SPECIES_ARCANINE, 50, MOVE_FLAMETHROWER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetPartyHp(&gEnemyParty[2], 0);
    ASSERT_STAYS_IN();
}
