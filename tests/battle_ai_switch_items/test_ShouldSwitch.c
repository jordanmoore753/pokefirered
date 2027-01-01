#include "test.h"

bool8 ShouldSwitch(void);
void HandleAction_ActionFinished(void);

/* The opponent has every reason to switch, and one Pokemon to switch to. */
static void SetUp(void)
{
    SetUpSingleBattle();
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gStatuses3[OPPONENT] = STATUS3_PERISH_SONG;
}

/* The opponent was hit by Earthquake, and has a Pidgeot that can respond well. */
static void SetUpGoodMatchup(void)
{
    SetUpSingleBattle();
    SetOpponentMon(1, SPECIES_PIDGEOT, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gLastLandedMoves[OPPONENT] = MOVE_EARTHQUAKE;
    gLastHitBy[OPPONENT] = PLAYER;
}

TEST("switches because of Perish Song")
{
    SetUp();
    ASSERT_EQ(ShouldSwitch(), TRUE);
    ASSERT_SWITCHES_TO(PARTY_SIZE);
}

TEST("switches because of Wonder Guard")
{
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_SHEDINJA, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(1, SPECIES_NINETALES, 50, MOVE_EMBER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SeedRandom1(3, 0);
    ASSERT_EQ(ShouldSwitch(), TRUE);
    ASSERT_SWITCHES_TO(1);
}

TEST("switches to absorb the opponent's move")
{
    SetUpSingleBattle();
    SetOpponentMon(1, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gLastLandedMoves[OPPONENT] = MOVE_EMBER;
    SeedRandom1(2, 1);
    ASSERT_EQ(ShouldSwitch(), TRUE);
    ASSERT_SWITCHES_TO(1);
}

TEST("switches because of Natural Cure")
{
    SetUpSingleBattle();
    SetOpponentMon(0, SPECIES_CHANSEY, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattleMons[OPPONENT].status1 = STATUS1_SLEEP_TURN(2);
    SeedRandom1(2, 1);
    ASSERT_EQ(ShouldSwitch(), TRUE);
    ASSERT_SWITCHES_TO(PARTY_SIZE);
}

TEST("switches to a Pokemon that is immune, one time in two")
{
    SetUpGoodMatchup();
    SeedRandom1(2, 0);
    ASSERT_EQ(ShouldSwitch(), TRUE);
    ASSERT_SWITCHES_TO(1);
    SeedRandom1(2, 1);
    ASSERT_EQ(ShouldSwitch(), FALSE);
}

TEST("switches to a Pokemon that resists, one time in three")
{
    SetUpGoodMatchup();
    SetOpponentMon(1, SPECIES_BRELOOM, 50, MOVE_MACH_PUNCH, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SeedRandom1(3, 0);
    ASSERT_EQ(ShouldSwitch(), TRUE);
    ASSERT_SWITCHES_TO(1);
    SeedRandom1(3, 1);
    ASSERT_EQ(ShouldSwitch(), FALSE);
    SeedRandom1(3, 2);
    ASSERT_EQ(ShouldSwitch(), FALSE);
}

TEST("won't leave for a better matchup if it has a super effective move")
{
    SetUpGoodMatchup();
    gBattleMons[OPPONENT].moves[0] = MOVE_BRICK_BREAK;
    /* First number: don't give up on absorbing. Second: do notice the move. */
    SeedRandom3(3, 0, 10, 1, 2, 0);
    ASSERT_EQ(ShouldSwitch(), FALSE);
    /* One time in ten it overlooks its own super effective move. */
    SeedRandom3(3, 0, 10, 0, 2, 0);
    ASSERT_EQ(ShouldSwitch(), TRUE);
}

TEST("won't leave for a better matchup if its stats are raised")
{
    SetUpGoodMatchup();
    gBattleMons[OPPONENT].statStages[STAT_ATK] = DEFAULT_STAT_STAGE + 4;
    SeedRandom1(2, 0);
    ASSERT_EQ(ShouldSwitch(), FALSE);
}

TEST("leaves because of Perish Song even if its stats are raised")
{
    SetUp();
    gBattleMons[OPPONENT].statStages[STAT_ATK] = DEFAULT_STAT_STAGE + 4;
    ASSERT_EQ(ShouldSwitch(), TRUE);
}

TEST("stays in without a reason to switch")
{
    SetUp();
    gStatuses3[OPPONENT] = 0;
    ASSERT_EQ(ShouldSwitch(), FALSE);
    ASSERT_NO_ACTION();
}

TEST("can't switch while trapped by a move")
{
    SetUp();
    gBattleMons[OPPONENT].status2 = STATUS2_WRAPPED_TURN(1);
    ASSERT_EQ(ShouldSwitch(), FALSE);
    gBattleMons[OPPONENT].status2 = STATUS2_ESCAPE_PREVENTION;
    ASSERT_EQ(ShouldSwitch(), FALSE);
    gBattleMons[OPPONENT].status2 = 0;
    gStatuses3[OPPONENT] |= STATUS3_ROOTED;
    ASSERT_EQ(ShouldSwitch(), FALSE);
}

TEST("can't switch out against Shadow Tag or Arena Trap")
{
    SetUp();
    gBattleMons[PLAYER].ability = ABILITY_SHADOW_TAG;
    ASSERT_EQ(ShouldSwitch(), FALSE);
    gBattleMons[PLAYER].ability = ABILITY_ARENA_TRAP;
    ASSERT_EQ(ShouldSwitch(), FALSE);
    gBattleMons[PLAYER].ability = ABILITY_NONE;
    gBattleMons[OPPONENT].ability = ABILITY_ARENA_TRAP; /* its own doesn't matter */
    ASSERT_EQ(ShouldSwitch(), TRUE);
}

TEST("known bug: thinks Arena Trap also holds Flying types")
{
    SetUp();
    gBattleMons[OPPONENT].type1 = TYPE_NORMAL;
    gBattleMons[OPPONENT].type2 = TYPE_FLYING;
    gBattleMons[PLAYER].ability = ABILITY_ARENA_TRAP;
    ASSERT_EQ(ShouldSwitch(), FALSE);
}

TEST("known bug: thinks Arena Trap also holds Pokemon with Levitate")
{
    SetUp();
    gBattleMons[OPPONENT].ability = ABILITY_LEVITATE;
    gBattleMons[PLAYER].ability = ABILITY_ARENA_TRAP;
    ASSERT_EQ(ShouldSwitch(), FALSE);
}

TEST("Magnet Pull holds Steel types")
{
    SetUp();
    gBattleMons[PLAYER].ability = ABILITY_MAGNET_PULL;
    ASSERT_EQ(ShouldSwitch(), TRUE);
    gBattleMons[OPPONENT].type1 = TYPE_STEEL;
    ASSERT_EQ(ShouldSwitch(), FALSE);
    gBattleMons[OPPONENT].type1 = TYPE_NORMAL;
    gBattleMons[OPPONENT].type2 = TYPE_STEEL;
    ASSERT_EQ(ShouldSwitch(), FALSE);
}

TEST("Magnet Pull also holds the Steel type partner of the Pokemon that has it")
{
    SetUpDoubleBattle();
    SetOpponentMon(2, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gStatuses3[OPPONENT] = STATUS3_PERISH_SONG;
    gBattleMons[OPPONENT].type1 = TYPE_STEEL;
    ASSERT_EQ(ShouldSwitch(), TRUE);
    gBattleMons[OPPONENT_2].ability = ABILITY_MAGNET_PULL;
    ASSERT_EQ(ShouldSwitch(), FALSE);
}

/* The battle engine would let it leave, see B_ACTION_SWITCH in battle_main.c. */
TEST("known bug: thinks a Steel type is held by its own Magnet Pull")
{
    SetUp();
    gBattleMons[OPPONENT].type1 = TYPE_STEEL;
    ASSERT_EQ(ShouldSwitch(), TRUE);
    gBattleMons[OPPONENT].ability = ABILITY_MAGNET_PULL;
    ASSERT_EQ(ShouldSwitch(), FALSE);
    ASSERT_EQ(AbilityBattleEffects(ABILITYEFFECT_CHECK_FIELD_EXCEPT_BATTLER, OPPONENT, ABILITY_MAGNET_PULL, 0, 0), 0);
}

/* Whether it switches for at least one of many random numbers. */
static bool32 CanSwitch(void)
{
    u32 i;

    for (i = 0; i < 100; i++)
    {
        gRngValue = i * 7919;
        if (ShouldSwitch())
            return TRUE;
    }
    return FALSE;
}

/* What the game does after the opponent's move, then back to choosing an action. */
static void FinishOwnAction(void)
{
    gBattlerAttacker = OPPONENT;
    HandleAction_ActionFinished();
    gActiveBattler = OPPONENT; /* was changed */
}

/*
 * gLastLandedMoves is cleared when a Pokemon's own action ends. So the AI only
 * reacts to a hit if its Pokemon acted first that turn, and was hit after that.
 */
TEST("known bug: forgets the move that hit it once it has acted, so it won't look for a better matchup")
{
    SetUpGoodMatchup();
    ASSERT_EQ(CanSwitch(), TRUE);
    FinishOwnAction();
    ASSERT_EQ(CanSwitch(), FALSE);
}

TEST("known bug: forgets the move that hit it once it has acted, so it won't look for one that absorbs it")
{
    SetUpSingleBattle();
    SetOpponentMon(1, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gLastLandedMoves[OPPONENT] = MOVE_EMBER;
    gLastHitBy[OPPONENT] = PLAYER;
    ASSERT_EQ(CanSwitch(), TRUE);
    FinishOwnAction();
    ASSERT_EQ(CanSwitch(), FALSE);
}

TEST("can't switch without another usable Pokemon")
{
    SetUp();
    SetPartyHp(&gEnemyParty[1], 0);
    ASSERT_EQ(ShouldSwitch(), FALSE);

    SetUp();
    MakeEgg(&gEnemyParty[1]);
    ASSERT_EQ(ShouldSwitch(), FALSE);

    SetUp();
    gBattleStruct->monToSwitchIntoId[OPPONENT] = 1;
    ASSERT_EQ(ShouldSwitch(), FALSE);
}

TEST("in doubles, the partner doesn't count as a Pokemon to switch to")
{
    SetUpDoubleBattle();
    gStatuses3[OPPONENT] = STATUS3_PERISH_SONG;
    ASSERT_EQ(ShouldSwitch(), FALSE);

    SetOpponentMon(2, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(ShouldSwitch(), TRUE);

    CASE("the partner is already switching to it");
    gBattleStruct->monToSwitchIntoId[OPPONENT_2] = 2;
    ASSERT_EQ(ShouldSwitch(), FALSE);

    CASE("the partner is absent, so its plans don't matter");
    gAbsentBattlerFlags = gBitTable[OPPONENT_2];
    ASSERT_EQ(ShouldSwitch(), TRUE);
}

TEST("looks for a Pokemon to switch to up to the last slot")
{
    SetUpSingleBattle();
    gStatuses3[OPPONENT] = STATUS3_PERISH_SONG;
    SetOpponentMon(5, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(ShouldSwitch(), TRUE);
}

TEST("in singles, isn't confused by leftover data from a double battle")
{
    SetUp();
    gBattlerPartyIndexes[PLAYER_2] = 1; /* leftover, as is the next line */
    gBattleStruct->monToSwitchIntoId[PLAYER_2] = 1;
    ASSERT_EQ(ShouldSwitch(), TRUE);
}

/* ---------- a teammate that resists, then Intimidate, then a tank ---------- */

bool8 ShouldSwitchIfLosingMatchup(void);
bool8 ShouldSwitchToIntimidate(void);
bool8 ShouldSwitchToTank(void);
s32 CalcDamageToTeammate(s32 slot, u32 attacker, u16 move);
s32 FindStrongestMove(u32 attacker, u32 defender, u16 *bestMove);
void CopyPlayerPartyMonToBattleData(u8 battlerId, u8 partyIndex);

TEST("prefers a teammate that resists, then one with Intimidate, then a tank")
{
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_RATICATE, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_GROWL, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(1, SPECIES_SNORLAX, 100, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_ARCANINE, 50, MOVE_FLAMETHROWER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(3, SPECIES_GOLEM, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattleMons[OPPONENT].hp = 1;
    CASE("all three");
    SeedRandom1(100, 15);
    ASSERT_EQ(ShouldSwitch(), TRUE);
    ASSERT_SWITCHES_TO(3);
    CASE("nobody resists");
    SetPartyHp(&gEnemyParty[3], 0);
    SeedRandom1(100, 15);
    ASSERT_EQ(ShouldSwitch(), TRUE);
    ASSERT_SWITCHES_TO(2);
    CASE("only the tank");
    SetPartyHp(&gEnemyParty[2], 0);
    SeedRandom1(100, 15);
    ASSERT_EQ(ShouldSwitch(), TRUE);
    ASSERT_SWITCHES_TO(1);
}

/* ---------- not switching back and forth ---------- */

/*
 * Plays out turns in which all three conditions always pass their roll, Intimidate
 * works, and the player uses its strongest move against the Pokemon it sees.
 * Returns the most turns in a row that the AI switched before a Pokemon fainted.
 * Switching again later on is fine: it saves a Pokemon that has been worn down.
 */
static u32 LongestSwitchStreak(u32 maxTurns)
{
    u32 turn, streak = 0, longest = 0;
    bool32 leaves;
    u16 move;
    s32 dmg, hp;
    u8 slot;

    for (turn = 0; turn < maxTurns; turn++)
    {
        FindStrongestMove(PLAYER, OPPONENT, &move);
        SeedRandom1(100, 15);
        leaves = ShouldSwitchIfLosingMatchup();
        if (!leaves)
        {
            SeedRandom1(100, 15);
            leaves = ShouldSwitchToIntimidate();
        }
        if (!leaves)
        {
            SeedRandom1(100, 15);
            leaves = ShouldSwitchToTank();
        }
        if (leaves)
        {
            if (++streak > longest)
                longest = streak;
            slot = AI_SWITCH_TARGET;
            gBattlerPartyIndexes[OPPONENT] = slot;
            gPlayerParty[5] = gEnemyParty[slot];
            CopyPlayerPartyMonToBattleData(OPPONENT, 5);
            if (gBattleMons[OPPONENT].ability == ABILITY_INTIMIDATE)
                gBattleMons[PLAYER].statStages[STAT_ATK]--;
        }
        else
        {
            streak = 0;
        }
        slot = gBattlerPartyIndexes[OPPONENT];
        dmg = CalcDamageToTeammate(slot, PLAYER, move);
        hp = GetMonData(&gEnemyParty[slot], MON_DATA_HP);
        if (dmg >= hp)
            break;
        gBattleMons[OPPONENT].hp = hp - dmg;
        SetPartyHp(&gEnemyParty[slot], hp - dmg);
    }
    return longest;
}

TEST("doesn't keep swapping two teammates with Intimidate")
{
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_RATICATE, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_ARCANINE, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_ARCANINE, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(LongestSwitchStreak(50), 1);
}

TEST("doesn't swap out a teammate that resists for one with Intimidate")
{
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_RATICATE, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_GROWL, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(1, SPECIES_ARCANINE, 50, MOVE_FLAMETHROWER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_GOLEM, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(LongestSwitchStreak(50), 1);
    ASSERT_EQ(gBattlerPartyIndexes[OPPONENT], 2);
}

TEST("doesn't keep swapping two tanks")
{
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_RATICATE, 70, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_SNORLAX, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_SNORLAX, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT(LongestSwitchStreak(50) <= 1);
}

TEST("doesn't keep swapping a tank and a teammate that is immune")
{
    SetUpSingleBattle();
    /* Gengar is immune to what hurts Snorlax, and Snorlax withstands what hurts Gengar. */
    SetPlayerMon(0, SPECIES_HYPNO, 50, MOVE_BRICK_BREAK, MOVE_PSYCHIC, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_GENGAR, 50, MOVE_SHADOW_BALL, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_SNORLAX, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(LongestSwitchStreak(50), 1);
}
