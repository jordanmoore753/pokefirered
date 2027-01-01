/*
 * Also covers BattleAI_DoAIProcessing and RecordLastUsedMoveByTarget, which are
 * only used here. These tests run the game's real AI scripts.
 */
#include "test.h"

void RecordLastUsedMoveByTarget(void);

static u8 Choose(u32 aiFlags)
{
    BattleAI_SetupAIData();
    AI_THINKING_STRUCT->aiFlags = aiFlags;
    return BattleAI_ChooseMoveOrAction();
}

static void SetScores(s8 score1, s8 score2, s8 score3, s8 score4)
{
    AI_THINKING_STRUCT->score[0] = score1;
    AI_THINKING_STRUCT->score[1] = score2;
    AI_THINKING_STRUCT->score[2] = score3;
    AI_THINKING_STRUCT->score[3] = score4;
}

TEST("chooses the move with the highest score")
{
    SetUpSingleBattle();
    SetScores(100, 90, 80, 0);
    ASSERT_EQ(BattleAI_ChooseMoveOrAction(), 0);
    SetScores(90, 100, 101, 95);
    ASSERT_EQ(BattleAI_ChooseMoveOrAction(), 2);
    SetScores(0, 1, 2, 3);
    ASSERT_EQ(BattleAI_ChooseMoveOrAction(), 3);
}

TEST("breaks ties at random")
{
    u32 i;

    SetUpSingleBattle();
    SetScores(100, 100, 100, 100);
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        SeedRandom1(4, i);
        ASSERT_EQ(BattleAI_ChooseMoveOrAction(), i);
    }
    ASSERT_RANDOM_CALLS(1);
}

TEST("known bug: in a tie that doesn't include the first move, the earliest one is twice as likely")
{
    SetUpSingleBattle();
    SetScores(50, 100, 100, 50);
    SeedRandom1(3, 0);
    ASSERT_EQ(BattleAI_ChooseMoveOrAction(), 1);
    SeedRandom1(3, 1);
    ASSERT_EQ(BattleAI_ChooseMoveOrAction(), 1);
    SeedRandom1(3, 2);
    ASSERT_EQ(BattleAI_ChooseMoveOrAction(), 2);
}

TEST("runs the script for each AI flag, for each move")
{
    /* AI_CheckBadMove lowers the score of Thunderbolt against a Ground type. */
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_SANDSLASH, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_THUNDERBOLT, MOVE_POUND, MOVE_THUNDERBOLT, MOVE_THUNDERBOLT);
    ASSERT_EQ(Choose(AI_SCRIPT_CHECK_BAD_MOVE), 1);
    ASSERT(AI_THINKING_STRUCT->score[0] < 100);
    ASSERT_EQ(AI_THINKING_STRUCT->score[1], 100);
    ASSERT(AI_THINKING_STRUCT->score[2] < 100);
    ASSERT(AI_THINKING_STRUCT->score[3] < 100);
    ASSERT_EQ(AI_THINKING_STRUCT->aiFlags, 0);
}

TEST("adds up the results of several scripts")
{
    /* Both useless moves lose points to AI_CheckBadMove. AI_TryToFaint prefers the knockout. */
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_SANDSLASH, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_VAPOREON, 50, MOVE_THUNDERBOLT, MOVE_POUND, MOVE_SURF, MOVE_THUNDER_WAVE);
    gBattleMons[PLAYER].hp = 60;
    ASSERT_EQ(Choose(AI_SCRIPT_CHECK_BAD_MOVE | AI_SCRIPT_TRY_TO_FAINT), 2);
    ASSERT(AI_THINKING_STRUCT->score[2] > 100);
}

TEST("gives moves without PP and empty slots a score of 0")
{
    SetUpSingleBattle();
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_POUND, MOVE_POUND, MOVE_NONE, MOVE_NONE);
    gBattleMons[OPPONENT].pp[0] = 0;
    BattleAI_SetupAIData();
    SetScores(100, 100, 100, 100);
    AI_THINKING_STRUCT->aiFlags = AI_SCRIPT_CHECK_BAD_MOVE;
    ASSERT_EQ(BattleAI_ChooseMoveOrAction(), 1);
    ASSERT_EQ(AI_THINKING_STRUCT->score[0], 0);
    ASSERT_EQ(AI_THINKING_STRUCT->score[2], 0);
    ASSERT_EQ(AI_THINKING_STRUCT->score[3], 0);
}

TEST("Safari Zone Pokemon either flee or watch")
{
    SetUpSingleBattle();
    gBattleStruct->safariEscapeFactor = 20; /* 100% */
    ASSERT_EQ(Choose(AI_SCRIPT_SAFARI), AI_CHOICE_FLEE);
    gBattleStruct->safariEscapeFactor = 0;
    ASSERT_EQ(Choose(AI_SCRIPT_SAFARI), AI_CHOICE_WATCH);
}

TEST("roaming Pokemon flee unless they are trapped")
{
    SetUpSingleBattle();
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_NONE, MOVE_POUND, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(Choose(AI_SCRIPT_ROAMING), AI_CHOICE_FLEE);
    gBattleMons[OPPONENT].status2 = STATUS2_ESCAPE_PREVENTION;
    ASSERT_EQ(Choose(AI_SCRIPT_ROAMING), 1);
}

TEST("RecordLastUsedMoveByTarget: remembers the target's last move")
{
    SetUpSingleBattle();
    gLastMoves[PLAYER] = MOVE_SURF;
    BattleAI_ChooseMoveOrAction();
    ASSERT_EQ(BATTLE_HISTORY->usedMoves[0].moves[0], MOVE_SURF);
    ASSERT_EQ(BATTLE_HISTORY->usedMoves[0].moves[1], MOVE_NONE);
}

TEST("RecordLastUsedMoveByTarget: keeps the player's two Pokemon apart")
{
    SetUpDoubleBattle();
    BATTLE_HISTORY->usedMoves[0].moves[0] = MOVE_SURF;
    gLastMoves[PLAYER_2] = MOVE_REST;
    gBattlerTarget = PLAYER_2;
    RecordLastUsedMoveByTarget();
    ASSERT_EQ(BATTLE_HISTORY->usedMoves[0].moves[0], MOVE_SURF);
    ASSERT_EQ(BATTLE_HISTORY->usedMoves[0].moves[1], MOVE_NONE);
    ASSERT_EQ(BATTLE_HISTORY->usedMoves[1].moves[0], MOVE_REST);
}

TEST("RecordLastUsedMoveByTarget: stores repeated moves again, and stops after eight")
{
    u32 i;

    SetUpSingleBattle();
    gLastMoves[PLAYER] = MOVE_SURF;
    for (i = 0; i < 8; i++)
        RecordLastUsedMoveByTarget();
    ASSERT_EQ(BATTLE_HISTORY->usedMoves[0].moves[1], MOVE_SURF);
    ASSERT_EQ(BATTLE_HISTORY->usedMoves[0].unknown[3], MOVE_SURF);
    gLastMoves[PLAYER] = MOVE_REST;
    RecordLastUsedMoveByTarget();
    ASSERT_EQ(BATTLE_HISTORY->usedMoves[0].unknown[3], MOVE_SURF);
    ASSERT_EQ(BATTLE_HISTORY->usedMoves[1].moves[0], MOVE_NONE);
}
