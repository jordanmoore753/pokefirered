#include "test.h"

TEST("gives the hold effect of an item")
{
    ASSERT_EQ(ItemId_GetHoldEffect(ITEM_NONE), HOLD_EFFECT_NONE);
    ASSERT_EQ(ItemId_GetHoldEffect(ITEM_POTION), HOLD_EFFECT_NONE);
    ASSERT_EQ(ItemId_GetHoldEffect(ITEM_LEFTOVERS), HOLD_EFFECT_LEFTOVERS);
    ASSERT_EQ(ItemId_GetHoldEffect(ITEM_CHOICE_BAND), HOLD_EFFECT_CHOICE_BAND);
}

TEST("treats invalid item numbers as no item")
{
    ASSERT_EQ(ItemId_GetHoldEffect(0xFFFF), HOLD_EFFECT_NONE);
}
