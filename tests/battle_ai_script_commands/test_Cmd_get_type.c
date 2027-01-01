#include "test.h"

static void Run(u8 which)
{
    Script(0x22);
    Byte(which);
    RUN(Cmd_get_type);
    ASSERT_CONTINUED();
}

TEST("gives a type of the user, the target or the considered move")
{
    SetUpSingleBattle();
    SetOpponentMon(0, SPECIES_GYARADOS, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetPlayerMon(0, SPECIES_GEODUDE, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    AI_THINKING_STRUCT->moveConsidered = MOVE_EMBER;

    Run(AI_TYPE1_USER);
    ASSERT_EQ(RESULT, TYPE_WATER);
    Run(AI_TYPE2_USER);
    ASSERT_EQ(RESULT, TYPE_FLYING);
    Run(AI_TYPE1_TARGET);
    ASSERT_EQ(RESULT, TYPE_ROCK);
    Run(AI_TYPE2_TARGET);
    ASSERT_EQ(RESULT, TYPE_GROUND);
    Run(AI_TYPE_MOVE);
    ASSERT_EQ(RESULT, TYPE_FIRE);
}

TEST("uses the current types, which can change during battle")
{
    SetUpSingleBattle();
    gBattleMons[OPPONENT].type1 = TYPE_GHOST;
    Run(AI_TYPE1_USER);
    ASSERT_EQ(RESULT, TYPE_GHOST);
}

TEST("with an unknown argument, keeps the last result")
{
    SetUpSingleBattle();
    RESULT = 99;
    Run(5);
    ASSERT_EQ(RESULT, 99);
}
