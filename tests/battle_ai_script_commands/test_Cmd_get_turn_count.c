#include "test.h"

TEST("gives the number of turns so far")
{
    SetUpSingleBattle();
    gBattleResults.battleTurnCounter = 42;
    Script(0x21);
    RUN(Cmd_get_turn_count);
    ASSERT_EQ(RESULT, 42);
    ASSERT_CONTINUED();
}
