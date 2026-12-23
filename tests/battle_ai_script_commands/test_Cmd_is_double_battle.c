#include "test.h"

static u32 IsDouble(void)
{
    RESULT = 99;
    Script(0x4C);
    RUN(Cmd_is_double_battle);
    ASSERT_CONTINUED();
    return RESULT;
}

TEST("gives 1 in double battles and 0 in single battles")
{
    SetUpSingleBattle();
    gBattleTypeFlags = ~BATTLE_TYPE_DOUBLE;
    ASSERT_EQ(IsDouble(), 0);
    gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE;
    ASSERT_EQ(IsDouble(), 1);
}
