#include "test.h"

TEST("remembers the ability of the player's Pokemon")
{
    SetUpSingleBattle();
    RecordAbilityBattle(PLAYER, ABILITY_STATIC);
    ASSERT_EQ(BATTLE_HISTORY->abilities[B_SIDE_PLAYER], ABILITY_STATIC);
    ASSERT_EQ(BATTLE_HISTORY->abilities[B_SIDE_OPPONENT], 0);
}

TEST("ignores the opponent's own Pokemon")
{
    SetUpSingleBattle();
    RecordAbilityBattle(OPPONENT, ABILITY_STATIC);
    ASSERT_EQ(BATTLE_HISTORY->abilities[B_SIDE_PLAYER], 0);
    ASSERT_EQ(BATTLE_HISTORY->abilities[B_SIDE_OPPONENT], 0);
}

TEST("known bug: in doubles, only remembers one ability for both of the player's Pokemon")
{
    SetUpDoubleBattle();
    RecordAbilityBattle(PLAYER, ABILITY_STATIC);
    RecordAbilityBattle(PLAYER_2, ABILITY_LEVITATE);
    ASSERT_EQ(BATTLE_HISTORY->abilities[B_SIDE_PLAYER], ABILITY_LEVITATE);
}
