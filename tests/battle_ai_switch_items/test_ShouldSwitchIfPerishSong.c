#include "test.h"

bool8 ShouldSwitchIfPerishSong(void);

TEST("switches on the last turn of Perish Song")
{
    SetUpSingleBattle();
    gStatuses3[OPPONENT] = STATUS3_PERISH_SONG;
    gDisableStructs[OPPONENT].perishSongTimer = 0;

    ASSERT_EQ(ShouldSwitchIfPerishSong(), TRUE);
    ASSERT_SWITCHES_TO(PARTY_SIZE);
}

TEST("stays in while Perish Song still has turns left")
{
    SetUpSingleBattle();
    gStatuses3[OPPONENT] = STATUS3_PERISH_SONG;
    gDisableStructs[OPPONENT].perishSongTimer = 1;

    ASSERT_EQ(ShouldSwitchIfPerishSong(), FALSE);
    ASSERT_NO_ACTION();
}

TEST("stays in without Perish Song, even though the timer is 0")
{
    SetUpSingleBattle();
    gStatuses3[OPPONENT] = ~STATUS3_PERISH_SONG;
    gDisableStructs[OPPONENT].perishSongTimer = 0;

    ASSERT_EQ(ShouldSwitchIfPerishSong(), FALSE);
    ASSERT_NO_ACTION();
}

TEST("only looks at the active battler")
{
    SetUpDoubleBattle();
    gStatuses3[OPPONENT] = STATUS3_PERISH_SONG;
    gActiveBattler = OPPONENT_2;
    ASSERT_EQ(ShouldSwitchIfPerishSong(), FALSE);

    gActiveBattler = OPPONENT;
    ASSERT_EQ(ShouldSwitchIfPerishSong(), TRUE);
}

TEST("in doubles, records the choice in the right-hand opponent's own slot")
{
    SetUpDoubleBattle();
    gBattleStruct->AI_monToSwitchIntoId[0] = 3;
    gBattleStruct->AI_monToSwitchIntoId[1] = 4;
    gActiveBattler = OPPONENT_2;
    gStatuses3[OPPONENT_2] = STATUS3_PERISH_SONG;

    ASSERT_EQ(ShouldSwitchIfPerishSong(), TRUE);
    ASSERT_SWITCHES_TO(PARTY_SIZE);
    ASSERT_EQ(gBattleStruct->AI_monToSwitchIntoId[0], 3);
}
