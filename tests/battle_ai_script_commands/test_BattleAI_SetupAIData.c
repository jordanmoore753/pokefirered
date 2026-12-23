#include "test.h"
#include "constants/opponents.h"

#define AI_SCRIPTS_FULL (AI_SCRIPT_CHECK_BAD_MOVE | AI_SCRIPT_TRY_TO_FAINT | AI_SCRIPT_CHECK_VIABILITY)

static void SetUp(void)
{
    SetUpSingleBattle();
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_BITE, MOVE_GROWL, MOVE_SURF);
}

TEST("every usable move starts with a score of 100")
{
    u32 i;

    SetUp();
    BattleAI_SetupAIData();
    for (i = 0; i < MAX_MON_MOVES; i++)
        ASSERT_EQ(AI_THINKING_STRUCT->score[i], 100);
}

TEST("moves that can't be used start with a score of 0")
{
    SetUp();
    gBattleMons[OPPONENT].moves[3] = MOVE_NONE;
    gBattleMons[OPPONENT].pp[1] = 0;
    gDisableStructs[OPPONENT].tauntTimer = 1; /* no Growl */
    BattleAI_SetupAIData();
    ASSERT_EQ(AI_THINKING_STRUCT->score[0], 100);
    ASSERT_EQ(AI_THINKING_STRUCT->score[1], 0);
    ASSERT_EQ(AI_THINKING_STRUCT->score[2], 0);
    ASSERT_EQ(AI_THINKING_STRUCT->score[3], 0);
}

TEST("rolls the damage of each move, from 85% to 100%")
{
    SetUp();
    SeedRandom3(16, 0, 16, 15, 16, 7);
    BattleAI_SetupAIData();
    ASSERT_EQ(AI_THINKING_STRUCT->simulatedRNG[0], 100);
    ASSERT_EQ(AI_THINKING_STRUCT->simulatedRNG[1], 85);
    ASSERT_EQ(AI_THINKING_STRUCT->simulatedRNG[2], 93);
    ASSERT_RANDOM_CALLS(4);
}

TEST("clears the data from the last turn")
{
    SetUp();
    memset(AI_THINKING_STRUCT, 0xFF, sizeof(*AI_THINKING_STRUCT));
    gBattleResources->AI_ScriptsStack->size = 3;
    BattleAI_SetupAIData();
    ASSERT_EQ(AI_THINKING_STRUCT->aiState, 0);
    ASSERT_EQ(AI_THINKING_STRUCT->movesetIndex, 0);
    ASSERT_EQ(AI_THINKING_STRUCT->moveConsidered, 0);
    ASSERT_EQ(AI_THINKING_STRUCT->funcResult, 0);
    ASSERT_EQ(AI_THINKING_STRUCT->aiAction, 0);
    ASSERT_EQ(AI_THINKING_STRUCT->aiLogicId, 0);
    ASSERT_EQ(gBattleResources->AI_ScriptsStack->size, 0);
}

TEST("in singles, targets the other side")
{
    SetUp();
    gBattlerAttacker = PLAYER;
    BattleAI_SetupAIData();
    ASSERT_EQ(gBattlerAttacker, OPPONENT);
    ASSERT_EQ(gBattlerTarget, PLAYER);
}

/* Makes the fifth random number, which is the one that picks the target, even or odd. */
static void SeedTarget(u16 value)
{
    u32 seed, state;

    for (seed = 1; ; seed++)
    {
        gRngValue = seed;
        Random();
        Random();
        Random();
        Random();
        state = Random() & BIT_FLANK;
        if (state == value)
            break;
    }
    gRngValue = seed;
}

TEST("in doubles, targets one of the player's Pokemon at random")
{
    SetUpDoubleBattle();
    gActiveBattler = OPPONENT_2;
    SeedTarget(0);
    BattleAI_SetupAIData();
    ASSERT_EQ(gBattlerAttacker, OPPONENT_2);
    ASSERT_EQ(gBattlerTarget, PLAYER);
    SeedTarget(BIT_FLANK);
    BattleAI_SetupAIData();
    ASSERT_EQ(gBattlerTarget, PLAYER_2);
}

TEST("in doubles, targets the other one if the chosen one is absent")
{
    SetUpDoubleBattle();
    gAbsentBattlerFlags = gBitTable[PLAYER];
    SeedTarget(0);
    BattleAI_SetupAIData();
    ASSERT_EQ(gBattlerTarget, PLAYER_2);
    gAbsentBattlerFlags = gBitTable[PLAYER_2];
    SeedTarget(BIT_FLANK);
    BattleAI_SetupAIData();
    ASSERT_EQ(gBattlerTarget, PLAYER);
}

TEST("chooses the AI scripts for the kind of battle")
{
    static const struct { const char *name; u32 flags; u32 scripts; } cases[] = {
        {"Safari Zone", BATTLE_TYPE_SAFARI, AI_SCRIPT_SAFARI},
        {"Safari Zone comes first", BATTLE_TYPE_SAFARI | BATTLE_TYPE_ROAMER, AI_SCRIPT_SAFARI},
        {"roaming Pokemon", BATTLE_TYPE_ROAMER, AI_SCRIPT_ROAMING},
        {"Trainer Tower", BATTLE_TYPE_TRAINER | BATTLE_TYPE_TRAINER_TOWER, AI_SCRIPTS_FULL},
        {"e-Reader trainer", BATTLE_TYPE_TRAINER | BATTLE_TYPE_EREADER_TRAINER, AI_SCRIPTS_FULL},
        {"Battle Tower", BATTLE_TYPE_TRAINER | BATTLE_TYPE_BATTLE_TOWER, AI_SCRIPTS_FULL},
        {"scripted wild battle", BATTLE_TYPE_WILD_SCRIPTED, AI_SCRIPT_CHECK_BAD_MOVE},
        {"legendary Pokemon", BATTLE_TYPE_LEGENDARY_FRLG, AI_SCRIPTS_FULL},
    };
    u32 i;

    for (i = 0; i < ARRAY_COUNT(cases); i++)
    {
        CASE(cases[i].name);
        SetUp();
        gTrainerBattleOpponent_A = TRAINER_NONE;
        gBattleTypeFlags = cases[i].flags;
        BattleAI_SetupAIData();
        ASSERT_EQ(AI_THINKING_STRUCT->aiFlags, cases[i].scripts);
    }

    CASE("secret base");
    SetUp();
    gTrainerBattleOpponent_A = TRAINER_SECRET_BASE;
    BattleAI_SetupAIData();
    ASSERT_EQ(AI_THINKING_STRUCT->aiFlags, AI_SCRIPTS_FULL);
}

TEST("uses the trainer's own AI scripts in a regular battle")
{
    SetUp();
    gTrainerBattleOpponent_A = TRAINER_LEADER_GIOVANNI;
    BattleAI_SetupAIData();
    ASSERT(gTrainers[TRAINER_LEADER_GIOVANNI].aiFlags != 0);
    ASSERT_EQ(AI_THINKING_STRUCT->aiFlags, gTrainers[TRAINER_LEADER_GIOVANNI].aiFlags);
}

TEST("doesn't give simple trainers more scripts than they should have")
{
    SetUp();
    gTrainerBattleOpponent_A = TRAINER_BOSS_GIOVANNI_2;
    ASSERT_EQ(gTrainers[TRAINER_BOSS_GIOVANNI_2].aiFlags, AI_SCRIPT_CHECK_BAD_MOVE);
    BattleAI_SetupAIData();
    ASSERT_EQ(AI_THINKING_STRUCT->aiFlags, AI_SCRIPT_CHECK_BAD_MOVE);
}
