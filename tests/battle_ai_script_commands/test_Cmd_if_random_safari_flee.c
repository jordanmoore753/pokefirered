#include "test.h"

/* Checks that the chance to flee is exactly this many percent. */
static void CheckChance(u8 escapeFactor, u8 rocks, u8 bait, u8 percent)
{
    gBattleStruct->safariEscapeFactor = escapeFactor;
    gBattleStruct->safariRockThrowCounter = rocks;
    gBattleStruct->safariBaitThrowCounter = bait;

    Script(0x46);
    Pointer(gJumpTarget);
    SeedRandom1(100, percent - 1);
    RUN(Cmd_if_random_safari_flee);
    ASSERT_JUMPED();
    if (percent < 100)
    {
        SeedRandom1(100, percent);
        RUN(Cmd_if_random_safari_flee);
        ASSERT_CONTINUED();
    }
    ASSERT_RANDOM_CALLS(1);
}

TEST("the chance to flee is 5% for every point of the escape factor")
{
    SetUpSingleBattle();
    CheckChance(3, 0, 0, 15);
    CheckChance(10, 0, 0, 50);
}

TEST("rocks double it, up to 100%")
{
    SetUpSingleBattle();
    CheckChance(3, 1, 0, 30);
    CheckChance(9, 1, 0, 90);
    CheckChance(11, 1, 0, 100);
}

TEST("bait divides it by four, down to 5%")
{
    SetUpSingleBattle();
    CheckChance(10, 0, 1, 10);
    CheckChance(3, 0, 1, 5);
}

TEST("rocks take precedence over bait")
{
    SetUpSingleBattle();
    CheckChance(4, 1, 1, 40);
}

TEST("never flees if the escape factor is 0")
{
    SetUpSingleBattle();
    gBattleStruct->safariEscapeFactor = 0;
    Script(0x46);
    Pointer(gJumpTarget);
    SeedRandom1(100, 0);
    RUN(Cmd_if_random_safari_flee);
    ASSERT_CONTINUED();
}
