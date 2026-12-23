/* The AI uses this to find out how much HP an item restores. */
#include "test.h"

static u8 HealAmount(u16 item)
{
    u8 offset = GetItemEffectParamOffset(item, 4, ITEM4_HEAL_HP);

    ASSERT(offset != 0);
    return gItemEffectTable[item - ITEM_POTION][offset];
}

TEST("finds the amount of HP that healing items restore")
{
    ASSERT_EQ(HealAmount(ITEM_POTION), 20);
    ASSERT_EQ(HealAmount(ITEM_SUPER_POTION), 50);
    ASSERT_EQ(HealAmount(ITEM_HYPER_POTION), 200);
    ASSERT_EQ(HealAmount(ITEM_MAX_POTION), ITEM6_HEAL_HP_FULL);
}

TEST("gives 0 for items that have no effect table")
{
    ASSERT_EQ(GetItemEffectParamOffset(ITEM_REPEL, 4, ITEM4_HEAL_HP), 0);
}

TEST("for items without the requested effect, gives the offset after the last parameter, not 0")
{
    ASSERT_EQ(GetItemEffectParamOffset(ITEM_ANTIDOTE, 4, ITEM4_HEAL_HP), ITEM_EFFECT_ARG_START);
}

TEST("for an Enigma Berry, uses the active battler's data")
{
    SetUpSingleBattle();
    gEnigmaBerries[OPPONENT].itemEffect[4] = ITEM4_HEAL_HP; /* has one parameter */
    gEnigmaBerries[OPPONENT].itemEffect[5] = ITEM5_EV_DEF;
    ASSERT_EQ(GetItemEffectParamOffset(ITEM_ENIGMA_BERRY, 5, ITEM5_EV_DEF), ITEM_EFFECT_ARG_START + 1);
    gActiveBattler = PLAYER;
    ASSERT_EQ(GetItemEffectParamOffset(ITEM_ENIGMA_BERRY, 5, ITEM5_EV_DEF), ITEM_EFFECT_ARG_START);
}
