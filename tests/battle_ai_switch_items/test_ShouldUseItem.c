/* Also covers GetAI_ItemType, which is only used here. */
#include "test.h"

bool8 ShouldUseItem(void);
u8 GetAI_ItemType(u8 itemId, const u8 *itemEffect);

static void SetUp(u16 item)
{
    SetUpSingleBattle();
    BATTLE_HISTORY->trainerItems[0] = item;
    BATTLE_HISTORY->itemsNo = 1;
}

static void SetHp(u16 hp, u16 maxHP)
{
    gBattleMons[OPPONENT].hp = hp;
    gBattleMons[OPPONENT].maxHP = maxHP;
}

TEST("GetAI_ItemType: sorts items into categories")
{
#define ITEM_TYPE(item) GetAI_ItemType(item, gItemEffectTable[item - ITEM_POTION])
    ASSERT_EQ(ITEM_TYPE(ITEM_FULL_RESTORE), AI_ITEM_FULL_RESTORE);
    ASSERT_EQ(ITEM_TYPE(ITEM_POTION), AI_ITEM_HEAL_HP);
    ASSERT_EQ(ITEM_TYPE(ITEM_MAX_POTION), AI_ITEM_HEAL_HP);
    ASSERT_EQ(ITEM_TYPE(ITEM_ANTIDOTE), AI_ITEM_CURE_CONDITION);
    ASSERT_EQ(ITEM_TYPE(ITEM_FULL_HEAL), AI_ITEM_CURE_CONDITION);
    ASSERT_EQ(ITEM_TYPE(ITEM_DIRE_HIT), AI_ITEM_X_STAT);
    ASSERT_EQ(ITEM_TYPE(ITEM_X_ATTACK), AI_ITEM_X_STAT);
    ASSERT_EQ(ITEM_TYPE(ITEM_X_DEFEND), AI_ITEM_X_STAT);
    ASSERT_EQ(ITEM_TYPE(ITEM_X_SPEED), AI_ITEM_X_STAT);
    ASSERT_EQ(ITEM_TYPE(ITEM_X_ACCURACY), AI_ITEM_X_STAT);
    ASSERT_EQ(ITEM_TYPE(ITEM_X_SPECIAL), AI_ITEM_X_STAT);
    ASSERT_EQ(ITEM_TYPE(ITEM_GUARD_SPEC), AI_ITEM_GUARD_SPECS);
    ASSERT_EQ(ITEM_TYPE(ITEM_ETHER), AI_ITEM_NOT_RECOGNIZABLE);
}

TEST("using an item takes it out of the trainer's bag and tells the battle engine")
{
    SetUp(ITEM_POTION);
    SetHp(1, 100);
    ASSERT_EQ(ShouldUseItem(), TRUE);
    ASSERT_EQ(ChosenAction(), B_ACTION_USE_ITEM);
    ASSERT_EQ(gBattleStruct->chosenItem[0], ITEM_POTION);
    ASSERT_EQ(gBattleStruct->AI_itemType[0], AI_ITEM_HEAL_HP);
    ASSERT_EQ(BATTLE_HISTORY->trainerItems[0], ITEM_NONE);
}

TEST("in doubles, the right-hand opponent uses its own slots")
{
    SetUpDoubleBattle();
    BATTLE_HISTORY->trainerItems[0] = ITEM_FULL_HEAL;
    BATTLE_HISTORY->itemsNo = 1;
    gActiveBattler = OPPONENT_2;
    gBattleMons[OPPONENT_2].status1 = STATUS1_BURN;
    ASSERT_EQ(ShouldUseItem(), TRUE);
    ASSERT_EQ(gBattleStruct->chosenItem[2], ITEM_FULL_HEAL);
    ASSERT_EQ(gBattleStruct->AI_itemType[1], AI_ITEM_CURE_CONDITION);
    ASSERT_EQ(gBattleStruct->AI_itemFlags[1], 1 << AI_HEAL_BURN);
    ASSERT_EQ(gBattleStruct->AI_itemFlags[0], 0);
}

TEST("Full Restore: used below a quarter of its HP")
{
    SetUp(ITEM_FULL_RESTORE);
    SetHp(25, 100);
    ASSERT_EQ(ShouldUseItem(), FALSE);
    SetHp(24, 100);
    ASSERT_EQ(ShouldUseItem(), TRUE);
    ASSERT_EQ(gBattleStruct->AI_itemType[0], AI_ITEM_FULL_RESTORE);

    SetUp(ITEM_FULL_RESTORE);
    SetHp(0, 100);
    ASSERT_EQ(ShouldUseItem(), FALSE);
}

TEST("Potions: used when none of the healing would be wasted")
{
    SetUp(ITEM_POTION); /* heals 20 */
    SetHp(80, 100);
    ASSERT_EQ(ShouldUseItem(), FALSE);
    SetHp(79, 100);
    ASSERT_EQ(ShouldUseItem(), TRUE);

    SetUp(ITEM_SUPER_POTION); /* heals 50 */
    SetHp(50, 100);
    ASSERT_EQ(ShouldUseItem(), FALSE);
    SetHp(49, 100);
    ASSERT_EQ(ShouldUseItem(), TRUE);
}

TEST("Potions: used below a quarter of its HP, even if some healing is wasted")
{
    SetUp(ITEM_HYPER_POTION); /* heals 200 */
    SetHp(25, 100);
    ASSERT_EQ(ShouldUseItem(), FALSE);
    SetHp(24, 100);
    ASSERT_EQ(ShouldUseItem(), TRUE);

    SetUp(ITEM_HYPER_POTION);
    SetHp(0, 100);
    ASSERT_EQ(ShouldUseItem(), FALSE);
}

TEST("status healers: used for each condition they cure")
{
    static const struct { const char *name; u16 item; u32 status1; u32 status2; u8 flag; } cases[] = {
        {"Awakening", ITEM_AWAKENING, STATUS1_SLEEP_TURN(1), 0, AI_HEAL_SLEEP},
        {"Antidote", ITEM_ANTIDOTE, STATUS1_POISON, 0, AI_HEAL_POISON},
        {"Antidote, badly poisoned", ITEM_ANTIDOTE, STATUS1_TOXIC_POISON, 0, AI_HEAL_POISON},
        {"Burn Heal", ITEM_BURN_HEAL, STATUS1_BURN, 0, AI_HEAL_BURN},
        {"Ice Heal", ITEM_ICE_HEAL, STATUS1_FREEZE, 0, AI_HEAL_FREEZE},
        {"Paralyze Heal", ITEM_PARALYZE_HEAL, STATUS1_PARALYSIS, 0, AI_HEAL_PARALYSIS},
        {"Full Heal, confused", ITEM_FULL_HEAL, 0, STATUS2_CONFUSION_TURN(1), AI_HEAL_CONFUSION},
    };
    u32 i;

    for (i = 0; i < ARRAY_COUNT(cases); i++)
    {
        CASE(cases[i].name);
        SetUp(cases[i].item);
        gBattleMons[OPPONENT].status1 = cases[i].status1;
        gBattleMons[OPPONENT].status2 = cases[i].status2;
        ASSERT_EQ(ShouldUseItem(), TRUE);
        ASSERT_EQ(gBattleStruct->AI_itemFlags[0], 1 << cases[i].flag);
    }
}

TEST("status healers: not used without a condition, or for one they don't cure")
{
    SetUp(ITEM_FULL_HEAL);
    ASSERT_EQ(ShouldUseItem(), FALSE);
    ASSERT_EQ(ChosenAction(), NO_ACTION);
    ASSERT_EQ(BATTLE_HISTORY->trainerItems[0], ITEM_FULL_HEAL);

    SetUp(ITEM_ANTIDOTE);
    gBattleMons[OPPONENT].status1 = STATUS1_ANY & ~STATUS1_PSN_ANY;
    ASSERT_EQ(ShouldUseItem(), FALSE);
}

TEST("Full Heal: reports every condition at once")
{
    SetUp(ITEM_FULL_HEAL);
    gBattleMons[OPPONENT].status1 = STATUS1_PARALYSIS;
    gBattleMons[OPPONENT].status2 = STATUS2_CONFUSION_TURN(2);
    ASSERT_EQ(ShouldUseItem(), TRUE);
    ASSERT_EQ(gBattleStruct->AI_itemFlags[0], (1 << AI_HEAL_PARALYSIS) | (1 << AI_HEAL_CONFUSION));
}

TEST("X items: used on the first turn only")
{
    static const struct { const char *name; u16 item; u8 flags; } cases[] = {
        {"X Attack", ITEM_X_ATTACK, 0x01},
        {"X Defend", ITEM_X_DEFEND, 0x02},
        {"X Speed", ITEM_X_SPEED, 0x04},
        {"X Special", ITEM_X_SPECIAL, 0x08},
        {"X Accuracy", ITEM_X_ACCURACY, 0x20},
        {"Dire Hit", ITEM_DIRE_HIT, 0x80},
    };
    u32 i;

    for (i = 0; i < ARRAY_COUNT(cases); i++)
    {
        CASE(cases[i].name);
        SetUp(cases[i].item);
        gDisableStructs[OPPONENT].isFirstTurn = 0;
        ASSERT_EQ(ShouldUseItem(), FALSE);
        gDisableStructs[OPPONENT].isFirstTurn = 2;
        ASSERT_EQ(ShouldUseItem(), TRUE);
        ASSERT_EQ(gBattleStruct->AI_itemFlags[0], cases[i].flags);
    }
}

TEST("Guard Spec: used on the first turn, unless Mist is already up")
{
    SetUp(ITEM_GUARD_SPEC);
    ASSERT_EQ(ShouldUseItem(), FALSE);
    gDisableStructs[OPPONENT].isFirstTurn = 1;
    gSideTimers[B_SIDE_OPPONENT].mistTimer = 1;
    ASSERT_EQ(ShouldUseItem(), FALSE);
    gSideTimers[B_SIDE_OPPONENT].mistTimer = 0;
    gSideTimers[B_SIDE_PLAYER].mistTimer = 1;
    ASSERT_EQ(ShouldUseItem(), TRUE);
}

TEST("later items are saved until few enough Pokemon are left")
{
    /* Item number i is available once there are at most (items - i + 1) Pokemon left. */
    SetUp(ITEM_NONE);
    BATTLE_HISTORY->trainerItems[1] = ITEM_POTION;
    BATTLE_HISTORY->itemsNo = 2;
    SetHp(1, 100);
    SetOpponentMon(1, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(2, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(ShouldUseItem(), FALSE);

    CASE("one of three has fainted");
    SetPartyHp(&gEnemyParty[2], 0);
    ASSERT_EQ(ShouldUseItem(), TRUE);
    ASSERT_EQ(BATTLE_HISTORY->trainerItems[1], ITEM_NONE);

    CASE("one of three is an egg");
    BATTLE_HISTORY->trainerItems[1] = ITEM_POTION;
    SetOpponentMon(2, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(ShouldUseItem(), FALSE);
    MakeEgg(&gEnemyParty[2]);
    ASSERT_EQ(ShouldUseItem(), TRUE);
}

TEST("skips items that have no effect in battle")
{
    SetUp(ITEM_REPEL);
    BATTLE_HISTORY->trainerItems[1] = ITEM_POTION;
    BATTLE_HISTORY->itemsNo = 2;
    SetHp(1, 100);
    ASSERT_EQ(ShouldUseItem(), TRUE);
    ASSERT_EQ(gBattleStruct->chosenItem[0], ITEM_POTION);
    ASSERT_EQ(BATTLE_HISTORY->trainerItems[0], ITEM_REPEL);
}

TEST("known bug: an item the AI doesn't understand stops it from using the ones after it")
{
    SetUp(ITEM_ETHER);
    BATTLE_HISTORY->trainerItems[1] = ITEM_POTION;
    BATTLE_HISTORY->itemsNo = 2;
    SetHp(1, 100);
    ASSERT_EQ(ShouldUseItem(), FALSE);
}

TEST("known bug: never uses an Enigma Berry, even though there is code for it")
{
    SetUp(ITEM_ENIGMA_BERRY);
    gSaveBlock1Ptr->enigmaBerry.itemEffect[4] = ITEM4_HEAL_HP;
    gSaveBlock1Ptr->enigmaBerry.itemEffect[6] = 20;
    SetHp(1, 100);
    ASSERT_EQ(ShouldUseItem(), FALSE);
}

TEST("does nothing without items")
{
    SetUp(ITEM_NONE);
    SetHp(1, 100);
    ASSERT_EQ(ShouldUseItem(), FALSE);
    ASSERT_NO_ACTION();
}

TEST("status healers: each one ignores all the conditions it doesn't cure")
{
    static const struct { const char *name; u16 item; u32 cures; } cases[] = {
        {"Awakening", ITEM_AWAKENING, STATUS1_SLEEP},
        {"Antidote", ITEM_ANTIDOTE, STATUS1_PSN_ANY},
        {"Burn Heal", ITEM_BURN_HEAL, STATUS1_BURN},
        {"Ice Heal", ITEM_ICE_HEAL, STATUS1_FREEZE},
        {"Paralyze Heal", ITEM_PARALYZE_HEAL, STATUS1_PARALYSIS},
    };
    u32 i;

    for (i = 0; i < ARRAY_COUNT(cases); i++)
    {
        CASE(cases[i].name);
        SetUp(cases[i].item);
        gBattleMons[OPPONENT].status1 = STATUS1_ANY & ~cases[i].cures;
        gBattleMons[OPPONENT].status2 = STATUS2_CONFUSION;
        ASSERT_EQ(ShouldUseItem(), FALSE);
        ASSERT_EQ(gBattleStruct->AI_itemFlags[0], 0);
    }
}

TEST("counts the Pokemon that are left up to the last slot")
{
    SetUp(ITEM_NONE);
    BATTLE_HISTORY->trainerItems[1] = ITEM_POTION;
    BATTLE_HISTORY->itemsNo = 2;
    SetHp(1, 100);
    SetOpponentMon(4, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(ShouldUseItem(), TRUE);
    BATTLE_HISTORY->trainerItems[1] = ITEM_POTION;
    SetOpponentMon(5, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(ShouldUseItem(), FALSE);
}
