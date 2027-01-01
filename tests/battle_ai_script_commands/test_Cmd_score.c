#include "test.h"

static void Run(s8 score, s8 change)
{
    AI_THINKING_STRUCT->movesetIndex = 1;
    AI_THINKING_STRUCT->score[0] = 100;
    AI_THINKING_STRUCT->score[1] = score;
    Script(0x04);
    Byte(change);
    RUN(Cmd_score);
    ASSERT_CONTINUED();
    ASSERT_EQ(AI_THINKING_STRUCT->score[0], 100);
}

TEST("adds to the score of the considered move only")
{
    SetUpSingleBattle();
    Run(100, 5);
    ASSERT_EQ(AI_THINKING_STRUCT->score[1], 105);
    Run(100, -12);
    ASSERT_EQ(AI_THINKING_STRUCT->score[1], 88);
}

TEST("the score can't go below 0")
{
    SetUpSingleBattle();
    Run(10, -10);
    ASSERT_EQ(AI_THINKING_STRUCT->score[1], 0);
    Run(10, -11);
    ASSERT_EQ(AI_THINKING_STRUCT->score[1], 0);
}

TEST("known bug: a score above 127 overflows and becomes 0")
{
    SetUpSingleBattle();
    Run(120, 7);
    ASSERT_EQ(AI_THINKING_STRUCT->score[1], 127);
    Run(120, 8);
    ASSERT_EQ(AI_THINKING_STRUCT->score[1], 0);
}
