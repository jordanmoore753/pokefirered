#include "test.h"

bool8 AreStatsRaised(void);

TEST("needs more than three stages in total")
{
    SetUpSingleBattle();
    ASSERT_EQ(AreStatsRaised(), FALSE);
    gBattleMons[OPPONENT].statStages[STAT_ATK] = DEFAULT_STAT_STAGE + 3;
    ASSERT_EQ(AreStatsRaised(), FALSE);
    gBattleMons[OPPONENT].statStages[STAT_ATK] = DEFAULT_STAT_STAGE + 4;
    ASSERT_EQ(AreStatsRaised(), TRUE);
}

TEST("adds up different stats")
{
    SetUpSingleBattle();
    gBattleMons[OPPONENT].statStages[STAT_SPEED] = DEFAULT_STAT_STAGE + 2;
    gBattleMons[OPPONENT].statStages[STAT_EVASION] = DEFAULT_STAT_STAGE + 1;
    ASSERT_EQ(AreStatsRaised(), FALSE);
    gBattleMons[OPPONENT].statStages[STAT_ACC] = DEFAULT_STAT_STAGE + 1;
    ASSERT_EQ(AreStatsRaised(), TRUE);
}

TEST("every stat counts")
{
    u32 i;

    SetUpSingleBattle();
    for (i = 0; i < NUM_BATTLE_STATS; i++)
    {
        gBattleMons[OPPONENT].statStages[i] = MAX_STAT_STAGE;
        ASSERT_EQ(AreStatsRaised(), TRUE);
        gBattleMons[OPPONENT].statStages[i] = DEFAULT_STAT_STAGE;
    }
}

TEST("lowered stats don't cancel out raised ones")
{
    SetUpSingleBattle();
    gBattleMons[OPPONENT].statStages[STAT_ATK] = DEFAULT_STAT_STAGE + 4;
    gBattleMons[OPPONENT].statStages[STAT_DEF] = MIN_STAT_STAGE;
    ASSERT_EQ(AreStatsRaised(), TRUE);
}

TEST("only looks at the active battler")
{
    SetUpSingleBattle();
    gBattleMons[PLAYER].statStages[STAT_ATK] = MAX_STAT_STAGE;
    ASSERT_EQ(AreStatsRaised(), FALSE);
}
