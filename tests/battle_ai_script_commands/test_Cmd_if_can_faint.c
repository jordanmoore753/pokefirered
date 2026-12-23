#include "test.h"

/* With these stats, Tackle does (22 * 35 * 100 / 100 / 50 + 2) * 1.5 = 25 damage. */
static void SetUp(u16 consideredMove)
{
    SetUpSingleBattle();
    gBattleMons[OPPONENT].attack = 100;
    gBattleMons[PLAYER].defense = 100;
    AI_THINKING_STRUCT->moveConsidered = consideredMove;
    AI_THINKING_STRUCT->movesetIndex = 2;
    AI_THINKING_STRUCT->simulatedRNG[2] = 100;
}

static void Run(u16 targetHp)
{
    gBattleMons[PLAYER].hp = targetHp;
    Script(0x3D);
    Pointer(gJumpTarget);
    RUN(Cmd_if_can_faint);
}

TEST("jumps if the considered move would knock out the target")
{
    SetUp(MOVE_TACKLE);
    Run(25);
    ASSERT_JUMPED();
    Run(26);
    ASSERT_CONTINUED();
    ASSERT_EQ(gBattleMoveDamage, 25);
}

TEST("uses the random damage roll that was made for this move slot")
{
    SetUp(MOVE_TACKLE);
    AI_THINKING_STRUCT->simulatedRNG[2] = 85; /* 21.25 */
    Run(21);
    ASSERT_JUMPED();
    Run(22);
    ASSERT_CONTINUED();
}

TEST("takes type effectiveness into account")
{
    SetUp(MOVE_TACKLE);
    SetPlayerMon(0, SPECIES_ONIX, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattleMons[PLAYER].defense = 100;
    Run(12);
    ASSERT_JUMPED();
    Run(13);
    ASSERT_CONTINUED();
}

TEST("ignores leftover damage modifiers")
{
    SetUp(MOVE_TACKLE);
    gDynamicBasePower = 200;
    gBattleStruct->dynamicMoveType = TYPE_FIRE;
    gBattleScripting.dmgMultiplier = 2;
    gCritMultiplier = 2;
    gMoveResultFlags = MOVE_RESULT_MISSED;
    Run(26);
    ASSERT_EQ(gBattleMoveDamage, 25);
    ASSERT_EQ(gMoveResultFlags, 0);
}

TEST("never jumps for status moves or ones with special damage rules")
{
    SetUp(MOVE_GROWL);
    Run(1);
    ASSERT_CONTINUED();
    SetUp(MOVE_SEISMIC_TOSS);
    Run(1);
    ASSERT_CONTINUED();
    Run(700);
    ASSERT_CONTINUED();
}

TEST("known bug: thinks a move that has no effect does 1 damage")
{
    SetUp(MOVE_TACKLE);
    SetPlayerMon(0, SPECIES_GENGAR, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    Run(1);
    ASSERT_JUMPED();
    Run(2);
    ASSERT_CONTINUED();
}
