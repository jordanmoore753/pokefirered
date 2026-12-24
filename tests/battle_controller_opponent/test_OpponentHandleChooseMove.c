/*
 * Runs when the opponent has decided to attack. Picks a move with the AI or at
 * random, and tells the battle engine which move slot to use on whom.
 */
#include "test.h"
#include "constants/opponents.h"

void OpponentHandleChooseMove(void);

#define USES_MOVE 10 /* what the game sends if the choice is a move */

/* Asks the opponent for a move the way the battle engine does. */
static void ChooseMove(void)
{
    struct ChooseMoveStruct moveInfo;
    u32 i;

    memset(&moveInfo, 0, sizeof(moveInfo));
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        moveInfo.moves[i] = gBattleMons[gActiveBattler].moves[i];
        moveInfo.currentPp[i] = gBattleMons[gActiveBattler].pp[i];
    }
    BtlController_EmitChooseMove(BUFFER_A, (gBattleTypeFlags & BATTLE_TYPE_DOUBLE) != 0, FALSE, &moveInfo);
    gBattleControllerExecFlags = gBitTable[gActiveBattler];
    OpponentHandleChooseMove();
    ASSERT_EQ(gBattleControllerExecFlags, 0); /* the engine can carry on */
}

static u8 ChosenSlot(void) { return ChosenActionParam() & 0xFF; }
static u8 ChosenTarget(void) { return ChosenActionParam() >> 8; }

/* The slots (as bits) that are chosen over many random numbers. */
static u32 SlotsChosen(void)
{
    u32 i, slots = 0;

    gRngValue = 0;
    for (i = 0; i < 100; i++)
    {
        ChooseMove();
        ASSERT_EQ(ChosenAction(), USES_MOVE);
        slots |= 1 << ChosenSlot();
    }
    return slots;
}

/* The battlers (as bits) that are targeted over many random numbers. */
static u32 TargetsChosen(void)
{
    u32 i, targets = 0;

    gRngValue = 0;
    for (i = 0; i < 100; i++)
    {
        ChooseMove();
        ASSERT_EQ(ChosenAction(), USES_MOVE);
        targets |= 1 << ChosenTarget();
    }
    return targets;
}

/* The only good choice is slot 1, as Thunderbolt doesn't affect Sandslash. */
static void SetUpOneGoodMove(u32 battleType)
{
    SetUpSingleBattle();
    gBattleTypeFlags = battleType;
    gTrainerBattleOpponent_A = TRAINER_AQUA_LEADER; /* uses AI_SCRIPT_CHECK_BAD_MOVE */
    SetPlayerMon(0, SPECIES_SANDSLASH, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_THUNDERBOLT, MOVE_POUND, MOVE_THUNDERBOLT, MOVE_THUNDERBOLT);
}

#define ONLY_SLOT_1 (1 << 1)
#define ALL_SLOTS 0xF

/* The opponent's only move is in slot 2. */
static void SetOnlyMove(u16 move)
{
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_NONE, MOVE_NONE, move, MOVE_NONE);
}

/* ---------- AI or random ---------- */

TEST("trainers choose with the AI")
{
    SetUpOneGoodMove(BATTLE_TYPE_TRAINER);
    ASSERT_EQ(SlotsChosen(), ONLY_SLOT_1);
}

TEST("the first battle uses the AI too")
{
    SetUpOneGoodMove(BATTLE_TYPE_FIRST_BATTLE);
    ASSERT_EQ(SlotsChosen(), ONLY_SLOT_1);
}

TEST("regular wild Pokemon choose at random")
{
    SetUpOneGoodMove(0);
    ASSERT_EQ(SlotsChosen(), ALL_SLOTS);
}

/* BattleAI_SetupAIData has AI scripts for these battles, but isn't reached. */
TEST("known bug: legendary Pokemon choose at random, although there are AI scripts for them")
{
    SetUpOneGoodMove(BATTLE_TYPE_LEGENDARY | BATTLE_TYPE_LEGENDARY_FRLG);
    ASSERT_EQ(SlotsChosen(), ALL_SLOTS);
    BattleAI_SetupAIData();
    ASSERT_EQ(AI_THINKING_STRUCT->aiFlags, AI_SCRIPT_CHECK_BAD_MOVE | AI_SCRIPT_TRY_TO_FAINT | AI_SCRIPT_CHECK_VIABILITY);
}

TEST("known bug: Pokemon in scripted wild battles choose at random, although there is an AI script for them")
{
    SetUpOneGoodMove(BATTLE_TYPE_WILD_SCRIPTED);
    ASSERT_EQ(SlotsChosen(), ALL_SLOTS);
    BattleAI_SetupAIData();
    ASSERT_EQ(AI_THINKING_STRUCT->aiFlags, AI_SCRIPT_CHECK_BAD_MOVE);
}

/* ---------- with the AI ---------- */

TEST("AI: reports the move slot, and the player's Pokemon as the target")
{
    u32 i;

    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        SetUpSingleBattle();
        gBattleMons[OPPONENT].moves[0] = MOVE_NONE;
        gBattleMons[OPPONENT].moves[i] = MOVE_TACKLE;
        gBattleMons[OPPONENT].pp[i] = 5;
        ChooseMove();
        ASSERT_EQ(ChosenAction(), USES_MOVE);
        ASSERT_EQ(ChosenSlot(), i);
        ASSERT_EQ(ChosenTarget(), PLAYER);
    }
}

TEST("AI: targets the user with moves that affect the user")
{
    SetUpSingleBattle();
    SetOnlyMove(MOVE_SWORDS_DANCE);
    ChooseMove();
    ASSERT_EQ(ChosenSlot(), 2);
    ASSERT_EQ(ChosenTarget(), OPPONENT);

    SetUpDoubleBattle();
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_SWORDS_DANCE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gActiveBattler = OPPONENT_2;
    ASSERT_EQ(TargetsChosen(), 1 << OPPONENT_2);
}

TEST("AI: in doubles, targets either of the player's Pokemon that are there")
{
    SetUpDoubleBattle();
    SetOnlyMove(MOVE_TACKLE);
    ASSERT_EQ(TargetsChosen(), 1 << PLAYER | 1 << PLAYER_2);
    gAbsentBattlerFlags = 1 << PLAYER;
    ASSERT_EQ(TargetsChosen(), 1 << PLAYER_2);
    gAbsentBattlerFlags = 1 << PLAYER_2;
    ASSERT_EQ(TargetsChosen(), 1 << PLAYER);
}

TEST("AI: aims moves that hit both opponents at the left one, or the right one if that is absent")
{
    SetUpDoubleBattle();
    SetOnlyMove(MOVE_SURF);
    ASSERT_EQ(TargetsChosen(), 1 << PLAYER);
    gAbsentBattlerFlags = 1 << PLAYER;
    ASSERT_EQ(TargetsChosen(), 1 << PLAYER_2);
}

TEST("AI: Safari Zone Pokemon run or watch carefully")
{
    SetUpSingleBattle();
    gBattleTypeFlags = BATTLE_TYPE_SAFARI;
    gBattleStruct->safariEscapeFactor = 20; /* 100% */
    ChooseMove();
    ASSERT_EQ(ChosenAction(), B_ACTION_RUN);
    gBattleStruct->safariEscapeFactor = 0;
    ChooseMove();
    ASSERT_EQ(ChosenAction(), B_ACTION_SAFARI_WATCH_CAREFULLY);
}

TEST("AI: roaming Pokemon run, or use a move if they are trapped")
{
    SetUpSingleBattle();
    gBattleTypeFlags = BATTLE_TYPE_ROAMER;
    SetOnlyMove(MOVE_TACKLE);
    ChooseMove();
    ASSERT_EQ(ChosenAction(), B_ACTION_RUN);
    gBattleMons[OPPONENT].status2 = STATUS2_ESCAPE_PREVENTION;
    ChooseMove();
    ASSERT_EQ(ChosenAction(), USES_MOVE);
    ASSERT_EQ(ChosenSlot(), 2);
    ASSERT_EQ(ChosenTarget(), PLAYER);
}

/* ---------- at random ---------- */

TEST("random: each slot is equally likely, and the player's Pokemon is the target")
{
    u32 i;

    SetUpSingleBattle();
    gBattleTypeFlags = 0;
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_BITE, MOVE_POUND, MOVE_SURF);
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        SeedRandom1(4, i);
        ChooseMove();
        ASSERT_RANDOM_CALLS(1);
        ASSERT_EQ(ChosenAction(), USES_MOVE);
        ASSERT_EQ(ChosenSlot(), i);
        ASSERT_EQ(ChosenTarget(), PLAYER);
    }
}

TEST("random: tries again if the slot is empty")
{
    SetUpSingleBattle();
    gBattleTypeFlags = 0;
    SetOnlyMove(MOVE_TACKLE);
    SeedRandom3(4, 0, 4, 3, 4, 2);
    ChooseMove();
    ASSERT_RANDOM_CALLS(3);
    ASSERT_EQ(ChosenSlot(), 2);
    ASSERT_EQ(SlotsChosen(), 1 << 2);
}

/* The battle engine rejects such a move, and asks again. */
TEST("random: doesn't check whether the move has PP left")
{
    SetUpSingleBattle();
    gBattleTypeFlags = 0;
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_BITE, MOVE_NONE, MOVE_NONE);
    gBattleMons[OPPONENT].pp[1] = 0;
    ASSERT_EQ(SlotsChosen(), 1 << 0 | 1 << 1);
}

TEST("random: targets the user with moves that affect the user")
{
    SetUpSingleBattle();
    gBattleTypeFlags = 0;
    SetOnlyMove(MOVE_SWORDS_DANCE);
    ASSERT_EQ(TargetsChosen(), 1 << OPPONENT);
    gBattleTypeFlags = BATTLE_TYPE_DOUBLE;
    ASSERT_EQ(TargetsChosen(), 1 << OPPONENT);
}

TEST("random: in doubles, targets one of the player's Pokemon at random")
{
    SetUpDoubleBattle();
    gBattleTypeFlags = BATTLE_TYPE_DOUBLE;
    SetOnlyMove(MOVE_TACKLE);
    SeedRandom2(4, 2, 4, 0);
    ChooseMove();
    ASSERT_EQ(ChosenTarget(), PLAYER);
    SeedRandom2(4, 2, 4, 2);
    ChooseMove();
    ASSERT_EQ(ChosenTarget(), PLAYER_2);
    ASSERT_EQ(TargetsChosen(), 1 << PLAYER | 1 << PLAYER_2);
}
