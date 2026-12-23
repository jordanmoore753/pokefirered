#include "test.h"

TEST("remembers the item of the player's Pokemon")
{
    SetUpSingleBattle();
    RecordItemEffectBattle(PLAYER, HOLD_EFFECT_LEFTOVERS);
    ASSERT_EQ(BATTLE_HISTORY->itemEffects[B_SIDE_PLAYER], HOLD_EFFECT_LEFTOVERS);
    ASSERT_EQ(BATTLE_HISTORY->itemEffects[B_SIDE_OPPONENT], 0);
}

TEST("ignores the opponent's own Pokemon")
{
    SetUpSingleBattle();
    RecordItemEffectBattle(OPPONENT, HOLD_EFFECT_LEFTOVERS);
    ASSERT_EQ(BATTLE_HISTORY->itemEffects[B_SIDE_PLAYER], 0);
    ASSERT_EQ(BATTLE_HISTORY->itemEffects[B_SIDE_OPPONENT], 0);
}

TEST("known bug: in doubles, only remembers one item for both of the player's Pokemon")
{
    SetUpDoubleBattle();
    RecordItemEffectBattle(PLAYER, HOLD_EFFECT_LEFTOVERS);
    RecordItemEffectBattle(PLAYER_2, HOLD_EFFECT_CHOICE_BAND);
    ASSERT_EQ(BATTLE_HISTORY->itemEffects[B_SIDE_PLAYER], HOLD_EFFECT_CHOICE_BAND);
}
