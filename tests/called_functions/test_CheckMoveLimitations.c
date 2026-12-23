#include "test.h"

static u8 Check(u8 check)
{
    return CheckMoveLimitations(OPPONENT, 0, check);
}

static void SetUp(void)
{
    SetUpSingleBattle();
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_BITE, MOVE_GROWL, MOVE_NONE);
}

#define SLOT_1 (1 << 0)
#define SLOT_2 (1 << 1)
#define SLOT_3 (1 << 2)
#define SLOT_4 (1 << 3)

TEST("finds the moves that can't be used, for each kind of limitation")
{
    SetUp();
    ASSERT_EQ(Check(MOVE_LIMITATION_ZEROMOVE), SLOT_4);

    CASE("no PP left");
    gBattleMons[OPPONENT].pp[1] = 0;
    ASSERT_EQ(Check(MOVE_LIMITATION_PP), SLOT_2 | SLOT_4);

    CASE("Disable");
    gDisableStructs[OPPONENT].disabledMove = MOVE_TACKLE;
    ASSERT_EQ(Check(MOVE_LIMITATION_DISABLED), SLOT_1);

    CASE("Torment");
    gLastMoves[OPPONENT] = MOVE_BITE;
    ASSERT_EQ(Check(MOVE_LIMITATION_TORMENTED), 0);
    gBattleMons[OPPONENT].status2 = STATUS2_TORMENT;
    ASSERT_EQ(Check(MOVE_LIMITATION_TORMENTED), SLOT_2);

    CASE("Taunt");
    gDisableStructs[OPPONENT].tauntTimer = 1;
    ASSERT_EQ(Check(MOVE_LIMITATION_TAUNT), SLOT_3 | SLOT_4);

    CASE("Imprison");
    ASSERT_EQ(Check(MOVE_LIMITATION_IMPRISON), 0);
    gStatuses3[PLAYER] = STATUS3_IMPRISONED_OTHERS; /* Snorlax also has Tackle, and empty slots */
    ASSERT_EQ(Check(MOVE_LIMITATION_IMPRISON), SLOT_1 | SLOT_4);
}

TEST("Encore and Choice Band only leave one move")
{
    SetUp();
    gDisableStructs[OPPONENT].encoreTimer = 1;
    gDisableStructs[OPPONENT].encoredMove = MOVE_BITE;
    ASSERT_EQ(Check(0), SLOT_1 | SLOT_3 | SLOT_4);

    SetUp();
    gBattleMons[OPPONENT].item = ITEM_CHOICE_BAND;
    ASSERT_EQ(Check(0), 0);
    gBattleStruct->choicedMove[OPPONENT] = MOVE_GROWL;
    ASSERT_EQ(Check(0), SLOT_1 | SLOT_2 | SLOT_4);
}

TEST("the AI's mask of 0xFF checks everything, and adds to moves already ruled out")
{
    SetUp();
    gBattleMons[OPPONENT].pp[0] = 0;
    ASSERT_EQ(CheckMoveLimitations(OPPONENT, 0, 0xFF), SLOT_1 | SLOT_4);
    ASSERT_EQ(CheckMoveLimitations(OPPONENT, SLOT_3, 0xFF), SLOT_1 | SLOT_3 | SLOT_4);
}
