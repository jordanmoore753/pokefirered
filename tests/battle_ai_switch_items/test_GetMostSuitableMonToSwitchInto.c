/* Also covers ModulateByTypeEffectiveness, which is only used here. */
#include "test.h"

void ModulateByTypeEffectiveness(u8 atkType, u8 defType1, u8 defType2, u8 *var);

static u8 Modulate(u8 atkType, u8 defType1, u8 defType2)
{
    u8 value = 40;

    ModulateByTypeEffectiveness(atkType, defType1, defType2, &value);
    return value;
}

TEST("ModulateByTypeEffectiveness: applies the type chart to both defending types")
{
    ASSERT_EQ(Modulate(TYPE_NORMAL, TYPE_NORMAL, TYPE_NORMAL), 40);
    ASSERT_EQ(Modulate(TYPE_FIRE, TYPE_GRASS, TYPE_NORMAL), 80);
    ASSERT_EQ(Modulate(TYPE_FIRE, TYPE_NORMAL, TYPE_GRASS), 80);
    ASSERT_EQ(Modulate(TYPE_FIRE, TYPE_GRASS, TYPE_BUG), 160);
    ASSERT_EQ(Modulate(TYPE_FIRE, TYPE_WATER, TYPE_ROCK), 10);
    ASSERT_EQ(Modulate(TYPE_FIRE, TYPE_WATER, TYPE_GRASS), 40);
    ASSERT_EQ(Modulate(TYPE_GROUND, TYPE_FIRE, TYPE_FLYING), 0);
}

TEST("ModulateByTypeEffectiveness: counts a single-typed Pokemon's type once")
{
    ASSERT_EQ(Modulate(TYPE_FIRE, TYPE_GRASS, TYPE_GRASS), 80);
}

TEST("ModulateByTypeEffectiveness: includes the immunities listed after the Foresight marker")
{
    ASSERT_EQ(Modulate(TYPE_NORMAL, TYPE_GHOST, TYPE_GHOST), 0);
    ASSERT_EQ(Modulate(TYPE_FIGHTING, TYPE_GHOST, TYPE_POISON), 0);
}

TEST("keeps a choice that was already made")
{
    SetUpSingleBattle();
    gBattleStruct->monToSwitchIntoId[OPPONENT] = 4;
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 4);
}

TEST("known bug: prefers the Pokemon that is weakest to the player's type")
{
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_NINETALES, 50, MOVE_EMBER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(1, SPECIES_VAPOREON, 50, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_TANGELA, 50, MOVE_EARTHQUAKE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(3, SPECIES_PERSIAN, 50, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 2);
}

TEST("moves on to the next best typing if the best one has no super effective move")
{
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_NINETALES, 50, MOVE_EMBER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(1, SPECIES_VAPOREON, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_SURF);
    SetOpponentMon(2, SPECIES_TANGELA, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(3, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 1);
}

TEST("between equal typings, prefers the first")
{
    SetUpSingleBattle();
    SetOpponentMon(2, SPECIES_PERSIAN, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(4, SPECIES_PERSIAN, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 2);
}

TEST("takes both of the player's types into account")
{
    /* Gyarados is Water/Flying. Breloom is weak to Flying only, and Golem to Water. */
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_GYARADOS, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_THUNDERBOLT, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_MACHAMP, 50, MOVE_ROCK_SLIDE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 2);
    SetOpponentMon(3, SPECIES_GOLEM, 50, MOVE_ROCK_SLIDE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 2); /* Golem: x4 Water, x0.5 Flying */
    SetPartyHp(&gEnemyParty[2], 0);
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 3);
}

TEST("skips the active Pokemon, fainted ones, and one about to switch in")
{
    SetUpDoubleBattle();
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_PERSIAN, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetPartyHp(&gEnemyParty[2], 0);
    SetOpponentMon(3, SPECIES_PERSIAN, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattleStruct->monToSwitchIntoId[OPPONENT_2] = 3;
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), PARTY_SIZE);

    SetOpponentMon(5, SPECIES_PERSIAN, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 5);

    CASE("an absent partner doesn't reserve its slot or its choice");
    gAbsentBattlerFlags = gBitTable[OPPONENT_2];
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 1);
}

TEST("known bug: doesn't skip eggs")
{
    SetUpSingleBattle();
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    MakeEgg(&gEnemyParty[1]);
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 1);
}

TEST("in doubles, picks one of the player's Pokemon at random to counter")
{
    SetUpDoubleBattle();
    SetPlayerMon(1, SPECIES_VAPOREON, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_PERSIAN, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(3, SPECIES_PERSIAN, 50, MOVE_THUNDERBOLT, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    SeedRandom1(4, 0);
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 2);
    ASSERT_RANDOM_CALLS(1);
    SeedRandom1(4, 2);
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 3);

    CASE("the chosen one is absent, so it counters the other");
    gAbsentBattlerFlags = gBitTable[PLAYER_2];
    SeedRandom1(4, 2);
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 2);
    gAbsentBattlerFlags = gBitTable[PLAYER];
    SeedRandom1(4, 0);
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 3);
}

TEST("without a super effective move, picks the move type that would do the most damage")
{
    /* Skarmory (Steel/Flying) resists Tackle, takes neutral damage from Surf. */
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_SKARMORY, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_EARTHQUAKE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_PERSIAN, 50, MOVE_RAZOR_LEAF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(3, SPECIES_PERSIAN, 50, MOVE_RAZOR_LEAF, MOVE_SURF, MOVE_NONE, MOVE_NONE);
    gCurrentMove = MOVE_TACKLE;
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 3);
}

TEST("the damage estimate ignores moves with a power of 1, such as Seismic Toss")
{
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_PIDGEOT, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_SEISMIC_TOSS, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gCurrentMove = MOVE_TACKLE;
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), PARTY_SIZE);
}

TEST("known bug: the damage estimate uses the last move used in battle, not the candidate's")
{
    /* Splash gets a higher estimate than Surf, as Normal is the active Persian's type. */
    SetUpSingleBattle();
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_PERSIAN, 50, MOVE_SPLASH, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gCurrentMove = MOVE_TACKLE;
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 2);
}

TEST("known bug: damage estimates above 255 wrap around")
{
    SetUpSingleBattle();
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_PERSIAN, 50, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gCurrentMove = MOVE_TACKLE;

    /* 22 * 35 * attack / 100 / 50 + 2. Tackle's is 1.5 times Surf's. */
    gBattleMons[PLAYER].defense = 100;
    gBattleMons[OPPONENT].attack = 1000; /* 156 and 234 */
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 1);
    gBattleMons[OPPONENT].attack = 1200; /* 186 and 279, which wraps to 23 */
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 2);
}

TEST("resets the damage modifiers before estimating")
{
    SetUpSingleBattle();
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gDynamicBasePower = 200;
    gBattleStruct->dynamicMoveType = TYPE_FIRE;
    gBattleScripting.dmgMultiplier = 2;
    gMoveResultFlags = MOVE_RESULT_MISSED;
    gCritMultiplier = 2;
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 1);
    ASSERT_EQ(gDynamicBasePower, 0);
    ASSERT_EQ(gBattleStruct->dynamicMoveType, 0);
    ASSERT_EQ(gBattleScripting.dmgMultiplier, 1);
    ASSERT_EQ(gMoveResultFlags, 0);
    ASSERT_EQ(gCritMultiplier, 1);
}

TEST("returns PARTY_SIZE if there's nobody to switch to")
{
    SetUpSingleBattle();
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), PARTY_SIZE);
}

TEST("looks at the whole party, and at all four moves")
{
    SetUpSingleBattle();
    SetOpponentMon(5, SPECIES_PERSIAN, 50, MOVE_SPLASH, MOVE_NONE, MOVE_NONE, MOVE_BRICK_BREAK);
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 5);

    CASE("when estimating damage");
    SetOpponentMon(4, SPECIES_PERSIAN, 50, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(5, SPECIES_PERSIAN, 50, MOVE_NONE, MOVE_NONE, MOVE_NONE, MOVE_TACKLE);
    gCurrentMove = MOVE_TACKLE;
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 5);
}

TEST("in singles, isn't confused by leftover data from a double battle")
{
    SetUpSingleBattle();
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattlerPartyIndexes[PLAYER_2] = 1; /* leftover, as is the next line */
    gBattleStruct->monToSwitchIntoId[PLAYER_2] = 1;
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 1);
}

TEST("compares typings up to the last slot")
{
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_NINETALES, 50, MOVE_EMBER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(1, SPECIES_VAPOREON, 50, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(5, SPECIES_TANGELA, 50, MOVE_EARTHQUAKE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(GetMostSuitableMonToSwitchInto(), 5);
}
