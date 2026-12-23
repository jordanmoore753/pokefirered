/* This function does a lot more. These are the two ways in which the AI uses it. */
#include "test.h"

static u8 OtherSideHas(u8 battler, u8 ability)
{
    return AbilityBattleEffects(ABILITYEFFECT_CHECK_OTHER_SIDE, battler, ability, 0, 0);
}

static u8 FieldHas(u8 ability)
{
    return AbilityBattleEffects(ABILITYEFFECT_FIELD_SPORT, 0, ability, 0, 0);
}

TEST("CHECK_OTHER_SIDE: finds an ability among the battler's opponents")
{
    SetUpDoubleBattle();
    ASSERT_EQ(OtherSideHas(OPPONENT, ABILITY_SHADOW_TAG), 0);
    gBattleMons[PLAYER_2].ability = ABILITY_SHADOW_TAG;
    ASSERT_EQ(OtherSideHas(OPPONENT, ABILITY_SHADOW_TAG), PLAYER_2 + 1);
    ASSERT_EQ(OtherSideHas(OPPONENT_2, ABILITY_SHADOW_TAG), PLAYER_2 + 1);
    ASSERT_EQ(OtherSideHas(PLAYER, ABILITY_SHADOW_TAG), 0);
    ASSERT_EQ(OtherSideHas(OPPONENT, ABILITY_ARENA_TRAP), 0);
}

TEST("FIELD_SPORT: finds an ability anywhere on the field")
{
    SetUpDoubleBattle();
    ASSERT_EQ(FieldHas(ABILITY_MAGNET_PULL), 0);
    gBattleMons[OPPONENT].ability = ABILITY_MAGNET_PULL;
    ASSERT_EQ(FieldHas(ABILITY_MAGNET_PULL), OPPONENT + 1);
    gBattleMons[OPPONENT].ability = ABILITY_NONE;
    gBattleMons[PLAYER].ability = ABILITY_MAGNET_PULL;
    ASSERT_EQ(FieldHas(ABILITY_MAGNET_PULL), PLAYER + 1);
}

TEST("only looks at battlers that are part of the battle")
{
    SetUpSingleBattle();
    gBattleMons[PLAYER_2].ability = ABILITY_SHADOW_TAG;
    ASSERT_EQ(OtherSideHas(OPPONENT, ABILITY_SHADOW_TAG), 0);
    ASSERT_EQ(FieldHas(ABILITY_SHADOW_TAG), 0);
}
