#include "test.h"

/* The base damage of a level 50 Pokemon is 22 * power * attack / defense / 50 + 2. */
static void SetUp(u16 move)
{
    SetUpSingleBattle();
    gBattleMons[OPPONENT].attack = 100;
    gBattleMons[OPPONENT].spAttack = 200;
    gBattleMons[PLAYER].defense = 100;
    gBattleMons[PLAYER].spDefense = 100;
    gCurrentMove = move;
    gCritMultiplier = 1;
    gBattleScripting.dmgMultiplier = 1;
}

static s32 Damage(void)
{
    AI_CalcDmg(OPPONENT, PLAYER);
    return gBattleMoveDamage;
}

TEST("calculates the damage of the current move")
{
    SetUp(MOVE_TACKLE); /* 35 power, physical */
    ASSERT_EQ(Damage(), 17);
    SetUp(MOVE_SURF); /* 95 power, special */
    ASSERT_EQ(Damage(), 85);
}

TEST("takes stat stages into account")
{
    SetUp(MOVE_TACKLE);
    gBattleMons[OPPONENT].statStages[STAT_ATK] = DEFAULT_STAT_STAGE + 2;
    ASSERT_EQ(Damage(), 32);
}

TEST("Reflect halves physical damage")
{
    SetUp(MOVE_TACKLE);
    gSideStatuses[B_SIDE_PLAYER] = SIDE_STATUS_REFLECT;
    ASSERT_EQ(Damage(), 9);
}

TEST("applies the critical hit and damage multipliers")
{
    SetUp(MOVE_TACKLE);
    gBattleScripting.dmgMultiplier = 2;
    ASSERT_EQ(Damage(), 34);
    gCritMultiplier = 2;
    ASSERT_EQ(Damage(), 68);
}

TEST("Charge doubles Electric moves only")
{
    SetUp(MOVE_THUNDERBOLT);
    ASSERT_EQ(Damage(), 85);
    gStatuses3[OPPONENT] = STATUS3_CHARGED_UP;
    ASSERT_EQ(Damage(), 170);
    gCurrentMove = MOVE_SURF;
    ASSERT_EQ(Damage(), 85);
}

TEST("Helping Hand adds half")
{
    SetUp(MOVE_SURF);
    gProtectStructs[OPPONENT].helpingHand = TRUE;
    ASSERT_EQ(Damage(), 127);
}

TEST("uses the dynamic base power once, then clears it")
{
    SetUp(MOVE_TACKLE);
    gDynamicBasePower = 70;
    ASSERT_EQ(Damage(), 32);
    ASSERT_EQ(gDynamicBasePower, 0);
    ASSERT_EQ(Damage(), 17);
}
