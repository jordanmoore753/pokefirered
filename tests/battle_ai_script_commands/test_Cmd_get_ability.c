#include "test.h"

static u32 Ability(u8 battler)
{
    RESULT = 99;
    Script(0x2F);
    Byte(battler);
    RUN(Cmd_get_ability);
    ASSERT_CONTINUED();
    return RESULT;
}

TEST("the AI knows its own ability")
{
    SetUpSingleBattle();
    gBattleMons[OPPONENT].ability = ABILITY_LEVITATE;
    BATTLE_HISTORY->abilities[B_SIDE_OPPONENT] = ABILITY_STATIC;
    ASSERT_EQ(Ability(AI_USER), ABILITY_LEVITATE);
    ASSERT_RANDOM_CALLS(0);
}

TEST("for the player, uses the ability it has seen")
{
    SetUpSingleBattle();
    gBattleMons[PLAYER].ability = ABILITY_IMMUNITY;
    BATTLE_HISTORY->abilities[B_SIDE_PLAYER] = ABILITY_THICK_FAT;
    ASSERT_EQ(Ability(AI_TARGET), ABILITY_THICK_FAT);
}

TEST("always knows if the player has an ability that prevents fleeing")
{
    static const u8 abilities[] = {ABILITY_SHADOW_TAG, ABILITY_MAGNET_PULL, ABILITY_ARENA_TRAP};
    u32 i;

    SetUpSingleBattle();
    for (i = 0; i < ARRAY_COUNT(abilities); i++)
    {
        gBattleMons[PLAYER].ability = abilities[i];
        ASSERT_EQ(Ability(AI_TARGET), abilities[i]);
    }
}

TEST("otherwise guesses one of the species' abilities, ignoring the real one")
{
    SetUpSingleBattle(); /* Snorlax has Immunity or Thick Fat. */
    gBattleMons[PLAYER].ability = ABILITY_LEVITATE;
    SeedRandom1(2, 1);
    ASSERT_EQ(Ability(AI_TARGET), ABILITY_IMMUNITY);
    SeedRandom1(2, 0);
    ASSERT_EQ(Ability(AI_TARGET), ABILITY_THICK_FAT);
    ASSERT_RANDOM_CALLS(1);
}

TEST("doesn't need to guess if the species has one ability")
{
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_GENGAR, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SeedRandom1(1, 0);
    ASSERT_EQ(Ability(AI_TARGET), ABILITY_LEVITATE);
    ASSERT_RANDOM_CALLS(0);
}

TEST("gives no ability for a species without any")
{
    SetUpSingleBattle();
    gBattleMons[PLAYER].species = SPECIES_NONE;
    ASSERT_EQ(Ability(AI_TARGET), ABILITY_NONE);
}

TEST("known bug: in doubles, an ability seen on one of the player's Pokemon is assumed for both")
{
    SetUpDoubleBattle();
    BATTLE_HISTORY->abilities[B_SIDE_PLAYER] = ABILITY_STATIC;
    ASSERT_EQ(Ability(AI_TARGET), ABILITY_STATIC);
    gBattlerTarget = PLAYER_2;
    ASSERT_EQ(Ability(AI_TARGET), ABILITY_STATIC);
}
