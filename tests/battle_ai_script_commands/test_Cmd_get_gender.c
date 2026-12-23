#include "test.h"

static u32 Gender(u8 battler)
{
    RESULT = 99;
    Script(0x49);
    Byte(battler);
    RUN(Cmd_get_gender);
    ASSERT_CONTINUED();
    return RESULT;
}

TEST("gives the gender of the user or the target")
{
    SetUpSingleBattle();
    gBattleMons[OPPONENT].personality = 0;
    gBattleMons[PLAYER].personality = 0xFF;
    ASSERT_EQ(Gender(AI_USER), MON_FEMALE);
    ASSERT_EQ(Gender(AI_TARGET), MON_MALE);
    SetPlayerMon(0, SPECIES_STARMIE, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(Gender(AI_TARGET), MON_GENDERLESS);
}
