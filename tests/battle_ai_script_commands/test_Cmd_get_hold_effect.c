#include "test.h"

static u32 HoldEffect(u8 battler)
{
    RESULT = 99;
    Script(0x48);
    Byte(battler);
    RUN(Cmd_get_hold_effect);
    ASSERT_CONTINUED();
    return RESULT;
}

TEST("the AI knows what its own Pokemon is holding")
{
    SetUpSingleBattle();
    ASSERT_EQ(HoldEffect(AI_USER), HOLD_EFFECT_NONE);
    gBattleMons[OPPONENT].item = ITEM_LEFTOVERS;
    ASSERT_EQ(HoldEffect(AI_USER), HOLD_EFFECT_LEFTOVERS);
}

TEST("for the player, only knows about items it has seen")
{
    SetUpSingleBattle();
    gBattleMons[PLAYER].item = ITEM_LEFTOVERS;
    ASSERT_EQ(HoldEffect(AI_TARGET), HOLD_EFFECT_NONE);
    BATTLE_HISTORY->itemEffects[B_SIDE_PLAYER] = HOLD_EFFECT_CHOICE_BAND;
    ASSERT_EQ(HoldEffect(AI_TARGET), HOLD_EFFECT_CHOICE_BAND);
}

TEST("known bug: in doubles, an item seen on one of the player's Pokemon is assumed for both")
{
    SetUpDoubleBattle();
    BATTLE_HISTORY->itemEffects[B_SIDE_PLAYER] = HOLD_EFFECT_CHOICE_BAND;
    gBattlerTarget = PLAYER_2;
    ASSERT_EQ(HoldEffect(AI_TARGET), HOLD_EFFECT_CHOICE_BAND);
}
