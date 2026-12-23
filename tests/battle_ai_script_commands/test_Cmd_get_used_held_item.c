#include "test.h"

static u32 UsedItem(u8 battler)
{
    Script(0x4D);
    Byte(battler);
    RUN(Cmd_get_used_held_item);
    ASSERT_CONTINUED();
    return RESULT;
}

TEST("gives the item that the user or the target has used up")
{
    SetUpSingleBattle();
    gBattleStruct->usedHeldItems[OPPONENT] = ITEM_ORAN_BERRY;
    gBattleStruct->usedHeldItems[PLAYER] = ITEM_SITRUS_BERRY;
    ASSERT_EQ(UsedItem(AI_USER), ITEM_ORAN_BERRY);
    ASSERT_EQ(UsedItem(AI_TARGET), ITEM_SITRUS_BERRY);
}

TEST("known bug: only gives the low byte of the item number")
{
    SetUpSingleBattle();
    gBattleStruct->usedHeldItems[OPPONENT] = 0x102;
    ASSERT_EQ(UsedItem(AI_USER), 0x02);
}
