#include "test.h"

static void SetUp(u16 move1, u16 move2, u16 move3, u16 move4)
{
    SetUpSingleBattle();
    SetOpponentMon(0, SPECIES_PERSIAN, 50, move1, move2, move3, move4);
    gBattleMons[OPPONENT].attack = 100;
    gBattleMons[OPPONENT].spAttack = 100;
    gBattleMons[PLAYER].defense = 100;
    gBattleMons[PLAYER].spDefense = 100;
    memset(AI_THINKING_STRUCT->simulatedRNG, 100, sizeof(AI_THINKING_STRUCT->simulatedRNG));
}

static u32 PowerOf(u8 slot)
{
    AI_THINKING_STRUCT->movesetIndex = slot;
    AI_THINKING_STRUCT->moveConsidered = gBattleMons[OPPONENT].moves[slot];
    Script(0x24);
    RUN(Cmd_get_how_powerful_move_is);
    ASSERT_CONTINUED();
    return RESULT;
}

TEST("tells whether the considered move does the most damage")
{
    SetUp(MOVE_TACKLE, MOVE_STRENGTH, MOVE_GROWL, MOVE_POUND);
    ASSERT_EQ(PowerOf(0), MOVE_NOT_MOST_POWERFUL);
    ASSERT_EQ(PowerOf(1), MOVE_MOST_POWERFUL);
    ASSERT_EQ(PowerOf(3), MOVE_NOT_MOST_POWERFUL);
}

TEST("compares damage, not base power")
{
    /* Strength gets the same type bonus, but Brick Break is super effective. */
    SetUp(MOVE_BRICK_BREAK, MOVE_STRENGTH, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(PowerOf(0), MOVE_MOST_POWERFUL);
    ASSERT_EQ(PowerOf(1), MOVE_NOT_MOST_POWERFUL);
}

TEST("moves that tie are both the most powerful")
{
    SetUp(MOVE_TACKLE, MOVE_TACKLE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(PowerOf(0), MOVE_MOST_POWERFUL);
    ASSERT_EQ(PowerOf(1), MOVE_MOST_POWERFUL);
}

TEST("includes the random damage roll of each move slot")
{
    SetUp(MOVE_TACKLE, MOVE_TACKLE, MOVE_NONE, MOVE_NONE);
    AI_THINKING_STRUCT->simulatedRNG[0] = 85;
    ASSERT_EQ(PowerOf(0), MOVE_NOT_MOST_POWERFUL);
    ASSERT_EQ(PowerOf(1), MOVE_MOST_POWERFUL);
}

TEST("a move always does at least 1 damage, even if it has no effect")
{
    SetUp(MOVE_TACKLE, MOVE_GROWL, MOVE_NONE, MOVE_NONE);
    SetPlayerMon(0, SPECIES_GENGAR, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(PowerOf(0), MOVE_MOST_POWERFUL);

    /* Damage that isn't 0 but rounds down to it is a 1 too, so these tie. */
    gBattleMons[OPPONENT].moves[1] = MOVE_POUND;
    ASSERT_EQ(PowerOf(0), MOVE_MOST_POWERFUL);
    ASSERT_EQ(PowerOf(1), MOVE_MOST_POWERFUL);
}

TEST("status moves and ones with special damage rules are discouraged")
{
    SetUp(MOVE_GROWL, MOVE_SEISMIC_TOSS, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(PowerOf(0), MOVE_POWER_DISCOURAGED);
    ASSERT_EQ(PowerOf(1), MOVE_POWER_DISCOURAGED);
}

TEST("powerful moves with a drawback are discouraged")
{
    static const u16 moves[] = {
        MOVE_EXPLOSION, MOVE_DREAM_EATER, MOVE_RAZOR_WIND, MOVE_SKY_ATTACK,
        MOVE_HYPER_BEAM, MOVE_SKULL_BASH, MOVE_SOLAR_BEAM, MOVE_SPIT_UP,
        MOVE_FOCUS_PUNCH, MOVE_SUPERPOWER, MOVE_ERUPTION, MOVE_OVERHEAT
    };
    u32 i;

    for (i = 0; i < ARRAY_COUNT(moves); i++)
    {
        SetUp(moves[i], MOVE_NONE, MOVE_NONE, MOVE_NONE);
        ASSERT_EQ(PowerOf(0), MOVE_POWER_DISCOURAGED);
    }
}

TEST("discouraged moves don't stop a weaker one from being the most powerful")
{
    SetUp(MOVE_HYPER_BEAM, MOVE_TACKLE, MOVE_EXPLOSION, MOVE_NONE);
    ASSERT_EQ(PowerOf(1), MOVE_MOST_POWERFUL);
}

TEST("ignores leftover damage modifiers")
{
    SetUp(MOVE_TACKLE, MOVE_STRENGTH, MOVE_NONE, MOVE_NONE);
    gDynamicBasePower = 200; /* would apply to the first move only */
    gBattleStruct->dynamicMoveType = TYPE_FIRE;
    gBattleScripting.dmgMultiplier = 2;
    gCritMultiplier = 2;
    gMoveResultFlags = MOVE_RESULT_MISSED;
    ASSERT_EQ(PowerOf(1), MOVE_MOST_POWERFUL);
    ASSERT_EQ(gBattleStruct->dynamicMoveType, 0);
    ASSERT_EQ(gBattleScripting.dmgMultiplier, 1);
    ASSERT_EQ(gCritMultiplier, 1);
    ASSERT_EQ(gMoveResultFlags, 0);
}

TEST("compares with all four moves")
{
    SetUp(MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_STRENGTH);
    ASSERT_EQ(PowerOf(0), MOVE_NOT_MOST_POWERFUL);
}

TEST("uses the type of the user, not the target")
{
    /* Both moves are neutral. Persian's type makes Strength (80) better than Surf (95). */
    SetUp(MOVE_STRENGTH, MOVE_SURF, MOVE_NONE, MOVE_NONE);
    gBattleMons[PLAYER].type1 = TYPE_FIGHTING;
    gBattleMons[PLAYER].type2 = TYPE_FIGHTING;
    ASSERT_EQ(PowerOf(0), MOVE_MOST_POWERFUL);
}

TEST("uses the attack of the user and the defense of the target")
{
    SetUp(MOVE_STRENGTH, MOVE_SURF, MOVE_NONE, MOVE_NONE);
    gBattleMons[OPPONENT].defense = 400;
    gBattleMons[OPPONENT].spDefense = 50;
    ASSERT_EQ(PowerOf(0), MOVE_MOST_POWERFUL);
    gBattleMons[PLAYER].attack = 10;
    gBattleMons[PLAYER].spAttack = 400;
    ASSERT_EQ(PowerOf(0), MOVE_MOST_POWERFUL);
    gBattleMons[PLAYER].defense = 400;
    ASSERT_EQ(PowerOf(0), MOVE_NOT_MOST_POWERFUL);
}
