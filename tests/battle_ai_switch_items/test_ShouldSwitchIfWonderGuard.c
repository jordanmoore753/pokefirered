#include "test.h"

bool8 ShouldSwitchIfWonderGuard(void);

/* Shedinja (Bug/Ghost) faces an opponent whose only move, Tackle, can't hurt it. */
static void SetUp(void)
{
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_SHEDINJA, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(gBattleMons[PLAYER].ability, ABILITY_WONDER_GUARD);
}

TEST("switches to a party member with a super effective move, two times in three")
{
    SetUp();
    SetOpponentMon(2, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_EMBER, MOVE_NONE, MOVE_NONE);

    SeedRandom1(3, 0);
    ASSERT_EQ(ShouldSwitchIfWonderGuard(), TRUE);
    ASSERT_SWITCHES_TO(2);
    ASSERT_RANDOM_CALLS(1);
}

TEST("the random check also passes on a 1")
{
    SetUp();
    SetOpponentMon(2, SPECIES_NINETALES, 50, MOVE_EMBER, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    SeedRandom1(3, 1);
    ASSERT_EQ(ShouldSwitchIfWonderGuard(), TRUE);
}

TEST("the random check fails on a 2")
{
    SetUp();
    SetOpponentMon(2, SPECIES_NINETALES, 50, MOVE_EMBER, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    SeedRandom1(3, 2);
    ASSERT_EQ(ShouldSwitchIfWonderGuard(), FALSE);
    ASSERT_NO_ACTION();
}

TEST("every super effective move gets its own random check")
{
    SetUp();
    SetOpponentMon(2, SPECIES_NINETALES, 50, MOVE_EMBER, MOVE_FLAMETHROWER, MOVE_NONE, MOVE_NONE);

    SeedRandom2(3, 2, 3, 0);
    ASSERT_EQ(ShouldSwitchIfWonderGuard(), TRUE);
    ASSERT_SWITCHES_TO(2);
    ASSERT_RANDOM_CALLS(2);
}

TEST("stays in if the active Pokemon already has a super effective move")
{
    SetUp();
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_BITE);
    SetOpponentMon(2, SPECIES_NINETALES, 50, MOVE_EMBER, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    SeedRandom1(3, 0);
    ASSERT_EQ(ShouldSwitchIfWonderGuard(), FALSE);
    ASSERT_RANDOM_CALLS(0);
}

TEST("stays in if nobody has a super effective move")
{
    SetUp();
    SetOpponentMon(1, SPECIES_VAPOREON, 50, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    ASSERT_EQ(ShouldSwitchIfWonderGuard(), FALSE);
    ASSERT_RANDOM_CALLS(0);
}

TEST("ignores the active slot, fainted Pokemon and eggs")
{
    SetUp();
    SetOpponentMon(0, SPECIES_NINETALES, 50, MOVE_EMBER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattleMons[OPPONENT].moves[0] = MOVE_TACKLE; /* only its party data knows Ember */
    SetOpponentMon(1, SPECIES_NINETALES, 50, MOVE_EMBER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetPartyHp(&gEnemyParty[1], 0);
    SetOpponentMon(2, SPECIES_NINETALES, 50, MOVE_EMBER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    MakeEgg(&gEnemyParty[2]);

    SeedRandom1(3, 0);
    ASSERT_EQ(ShouldSwitchIfWonderGuard(), FALSE);
    ASSERT_RANDOM_CALLS(0);
}

TEST("stays in if the player's Pokemon doesn't have Wonder Guard")
{
    SetUp();
    gBattleMons[PLAYER].ability = ABILITY_NONE;
    SetOpponentMon(2, SPECIES_NINETALES, 50, MOVE_EMBER, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    SeedRandom1(3, 0);
    ASSERT_EQ(ShouldSwitchIfWonderGuard(), FALSE);
}

TEST("never applies in double battles")
{
    SetUp();
    SetOpponentMon(2, SPECIES_NINETALES, 50, MOVE_EMBER, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattleTypeFlags |= BATTLE_TYPE_DOUBLE;

    SeedRandom1(3, 0);
    ASSERT_EQ(ShouldSwitchIfWonderGuard(), FALSE);
}

TEST("looks at the whole party, and at all four moves")
{
    SetUp();
    SetOpponentMon(5, SPECIES_NINETALES, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_EMBER);
    SeedRandom1(3, 0);
    ASSERT_EQ(ShouldSwitchIfWonderGuard(), TRUE);
    ASSERT_SWITCHES_TO(5);
}
