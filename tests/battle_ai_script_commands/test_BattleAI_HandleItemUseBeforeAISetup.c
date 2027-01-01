#include "test.h"
#include "constants/opponents.h"

static void SetUp(u32 typeFlags)
{
    SetUpSingleBattle();
    gBattleTypeFlags = typeFlags;
    gTrainerBattleOpponent_A = TRAINER_LEADER_GIOVANNI; /* 2 Hyper Potions, 1 Full Heal */
}

TEST("loads the trainer's items")
{
    SetUp(BATTLE_TYPE_TRAINER);
    BattleAI_HandleItemUseBeforeAISetup();
    ASSERT_EQ(BATTLE_HISTORY->itemsNo, 3);
    ASSERT_EQ(BATTLE_HISTORY->trainerItems[0], ITEM_HYPER_POTION);
    ASSERT_EQ(BATTLE_HISTORY->trainerItems[1], ITEM_HYPER_POTION);
    ASSERT_EQ(BATTLE_HISTORY->trainerItems[2], ITEM_FULL_HEAL);
    ASSERT_EQ(BATTLE_HISTORY->trainerItems[3], ITEM_NONE);
}

TEST("forgets everything about the previous battle")
{
    SetUp(BATTLE_TYPE_TRAINER);
    memset(BATTLE_HISTORY, 0xFF, sizeof(*BATTLE_HISTORY));
    gTrainerBattleOpponent_A = TRAINER_NONE;
    BattleAI_HandleItemUseBeforeAISetup();
    ASSERT_EQ(BATTLE_HISTORY->itemsNo, 0);
    ASSERT_EQ(BATTLE_HISTORY->trainerItems[0], ITEM_NONE);
    ASSERT_EQ(BATTLE_HISTORY->abilities[B_SIDE_PLAYER], ABILITY_NONE);
    ASSERT_EQ(BATTLE_HISTORY->itemEffects[B_SIDE_PLAYER], HOLD_EFFECT_NONE);
    ASSERT_EQ(BATTLE_HISTORY->usedMoves[1].unknown[3], MOVE_NONE);
}

TEST("only regular trainers get items")
{
    static const struct { const char *name; u32 flags; } cases[] = {
        {"wild Pokemon", 0},
        {"Trainer Tower", BATTLE_TYPE_TRAINER | BATTLE_TYPE_TRAINER_TOWER},
        {"e-Reader trainer", BATTLE_TYPE_TRAINER | BATTLE_TYPE_EREADER_TRAINER},
        {"Battle Tower", BATTLE_TYPE_TRAINER | BATTLE_TYPE_BATTLE_TOWER},
        {"Safari Zone", BATTLE_TYPE_TRAINER | BATTLE_TYPE_SAFARI},
        {"link battle", BATTLE_TYPE_TRAINER | BATTLE_TYPE_LINK},
    };
    u32 i;

    for (i = 0; i < ARRAY_COUNT(cases); i++)
    {
        CASE(cases[i].name);
        SetUp(cases[i].flags);
        BattleAI_HandleItemUseBeforeAISetup();
        ASSERT_EQ(BATTLE_HISTORY->itemsNo, 0);
        ASSERT_EQ(BATTLE_HISTORY->trainerItems[0], ITEM_NONE);
    }

    CASE("secret base");
    SetUp(BATTLE_TYPE_TRAINER);
    gTrainerBattleOpponent_A = TRAINER_SECRET_BASE;
    BattleAI_HandleItemUseBeforeAISetup();
    ASSERT_EQ(BATTLE_HISTORY->itemsNo, 0);
}

TEST("also prepares the AI for its first move")
{
    SetUp(BATTLE_TYPE_TRAINER);
    BattleAI_HandleItemUseBeforeAISetup();
    ASSERT_EQ(AI_THINKING_STRUCT->score[0], 100);
    ASSERT_EQ(AI_THINKING_STRUCT->aiFlags, gTrainers[TRAINER_LEADER_GIOVANNI].aiFlags);
}
