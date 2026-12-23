#include "test.h"

bool8 ShouldSwitchIfNaturalCure(void);

static void SetUp(u16 lastLandedMove)
{
    SetUpSingleBattle();
    SetOpponentMon(0, SPECIES_CHANSEY, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(gBattleMons[OPPONENT].ability, ABILITY_NATURAL_CURE);
    gBattleMons[OPPONENT].status1 = STATUS1_SLEEP_TURN(3);
    gLastLandedMoves[OPPONENT] = lastLandedMove;
}

TEST("if it wasn't hit, switches when the first coin flip succeeds")
{
    SetUp(MOVE_NONE);
    SeedRandom1(2, 1);
    ASSERT_EQ(ShouldSwitchIfNaturalCure(), TRUE);
    ASSERT_SWITCHES_TO(PARTY_SIZE);
    ASSERT_RANDOM_CALLS(1);

    SetUp(0xFFFF);
    SeedRandom1(2, 1);
    ASSERT_EQ(ShouldSwitchIfNaturalCure(), TRUE);
    ASSERT_SWITCHES_TO(PARTY_SIZE);
    ASSERT_RANDOM_CALLS(1);
}

TEST("if it wasn't hit, gets three coin flips in total")
{
    SetUp(MOVE_NONE);
    SeedRandom2(2, 0, 2, 1);
    ASSERT_EQ(ShouldSwitchIfNaturalCure(), TRUE);
    ASSERT_RANDOM_CALLS(2);

    SetUp(MOVE_NONE);
    SeedRandom3(2, 0, 2, 0, 2, 1);
    ASSERT_EQ(ShouldSwitchIfNaturalCure(), TRUE);
    ASSERT_SWITCHES_TO(PARTY_SIZE);
    ASSERT_RANDOM_CALLS(3);

    SetUp(MOVE_NONE);
    SeedRandom3(2, 0, 2, 0, 2, 0);
    ASSERT_EQ(ShouldSwitchIfNaturalCure(), FALSE);
    ASSERT_NO_ACTION();
    ASSERT_RANDOM_CALLS(3);
}

TEST("if hit by a status move, gets two coin flips")
{
    SetUp(MOVE_GROWL);
    SeedRandom1(2, 1);
    ASSERT_EQ(ShouldSwitchIfNaturalCure(), TRUE);
    ASSERT_SWITCHES_TO(PARTY_SIZE);
    ASSERT_RANDOM_CALLS(1);

    SetUp(MOVE_GROWL);
    SeedRandom2(2, 0, 2, 1);
    ASSERT_EQ(ShouldSwitchIfNaturalCure(), TRUE);
    ASSERT_SWITCHES_TO(PARTY_SIZE);

    SetUp(MOVE_GROWL);
    SeedRandom2(2, 0, 2, 0);
    ASSERT_EQ(ShouldSwitchIfNaturalCure(), FALSE);
    ASSERT_RANDOM_CALLS(2);
}

TEST("if hit by an attack, prefers a Pokemon that is immune to it and can hit back hard")
{
    SetUp(MOVE_EARTHQUAKE);
    gLastHitBy[OPPONENT] = PLAYER;
    SetOpponentMon(1, SPECIES_BRELOOM, 50, MOVE_MACH_PUNCH, MOVE_NONE, MOVE_NONE, MOVE_NONE); /* resists */
    SetOpponentMon(2, SPECIES_PIDGEOT, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE); /* immune */

    SeedRandom1(2, 0);
    ASSERT_EQ(ShouldSwitchIfNaturalCure(), TRUE);
    ASSERT_SWITCHES_TO(2);
}

TEST("if hit by an attack, settles for a Pokemon that resists it and can hit back hard")
{
    SetUp(MOVE_EARTHQUAKE);
    gLastHitBy[OPPONENT] = PLAYER;
    SetOpponentMon(1, SPECIES_BRELOOM, 50, MOVE_MACH_PUNCH, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    SeedRandom1(2, 0);
    ASSERT_EQ(ShouldSwitchIfNaturalCure(), TRUE);
    ASSERT_SWITCHES_TO(1);
}

TEST("if hit by an attack nobody can answer, gets one coin flip")
{
    SetUp(MOVE_EARTHQUAKE);
    gLastHitBy[OPPONENT] = PLAYER;
    SeedRandom1(2, 1);
    ASSERT_EQ(ShouldSwitchIfNaturalCure(), TRUE);
    ASSERT_SWITCHES_TO(PARTY_SIZE);

    SetUp(MOVE_EARTHQUAKE);
    gLastHitBy[OPPONENT] = PLAYER;
    SeedRandom1(2, 0);
    ASSERT_EQ(ShouldSwitchIfNaturalCure(), FALSE);
    ASSERT_RANDOM_CALLS(1);
}

TEST("needs at least half of its HP")
{
    SetUp(MOVE_NONE);
    gBattleMons[OPPONENT].maxHP = 201;
    gBattleMons[OPPONENT].hp = 100;
    SeedRandom1(2, 1);
    ASSERT_EQ(ShouldSwitchIfNaturalCure(), TRUE);

    gBattleMons[OPPONENT].hp = 99;
    SeedRandom1(2, 1);
    ASSERT_EQ(ShouldSwitchIfNaturalCure(), FALSE);
    ASSERT_RANDOM_CALLS(0);
}

TEST("needs to be asleep. Other status conditions don't count")
{
    SetUp(MOVE_NONE);
    gBattleMons[OPPONENT].status1 = STATUS1_ANY & ~STATUS1_SLEEP;
    SeedRandom1(2, 1);
    ASSERT_EQ(ShouldSwitchIfNaturalCure(), FALSE);
}

TEST("needs the Natural Cure ability")
{
    SetUp(MOVE_NONE);
    gBattleMons[OPPONENT].ability = ABILITY_SERENE_GRACE;
    SeedRandom1(2, 1);
    ASSERT_EQ(ShouldSwitchIfNaturalCure(), FALSE);
}
