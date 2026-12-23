#include "test.h"

static u32 Highest(u16 species, u16 targetSpecies, u16 move1, u16 move2)
{
    SetUpSingleBattle();
    SetOpponentMon(0, species, 50, move1, move2, MOVE_NONE, MOVE_NONE);
    SetPlayerMon(0, targetSpecies, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    RESULT = 9999;
    Script(0x30);
    RUN(Cmd_get_highest_type_effectiveness);
    ASSERT_CONTINUED();
    return RESULT;
}

TEST("gives the effectiveness of a move")
{
    ASSERT_EQ(Highest(SPECIES_PERSIAN, SPECIES_SNORLAX, MOVE_SURF, MOVE_NONE), AI_EFFECTIVENESS_x1);
    ASSERT_EQ(Highest(SPECIES_PERSIAN, SPECIES_SNORLAX, MOVE_BRICK_BREAK, MOVE_NONE), AI_EFFECTIVENESS_x2);
    ASSERT_EQ(Highest(SPECIES_PERSIAN, SPECIES_GOLEM, MOVE_SURF, MOVE_NONE), AI_EFFECTIVENESS_x4);
    ASSERT_EQ(Highest(SPECIES_PERSIAN, SPECIES_VAPOREON, MOVE_SURF, MOVE_NONE), AI_EFFECTIVENESS_x0_5);
    ASSERT_EQ(Highest(SPECIES_PERSIAN, SPECIES_KINGDRA, MOVE_SURF, MOVE_NONE), AI_EFFECTIVENESS_x0_25);
    ASSERT_EQ(Highest(SPECIES_PERSIAN, SPECIES_PIDGEOT, MOVE_EARTHQUAKE, MOVE_NONE), AI_EFFECTIVENESS_x0);
}

TEST("is the same for moves of the user's own type")
{
    ASSERT_EQ(Highest(SPECIES_VAPOREON, SPECIES_NINETALES, MOVE_SURF, MOVE_NONE), AI_EFFECTIVENESS_x2);
    ASSERT_EQ(Highest(SPECIES_VAPOREON, SPECIES_GOLEM, MOVE_SURF, MOVE_NONE), AI_EFFECTIVENESS_x4);
    ASSERT_EQ(Highest(SPECIES_VAPOREON, SPECIES_VAPOREON, MOVE_SURF, MOVE_NONE), AI_EFFECTIVENESS_x0_5);
    ASSERT_EQ(Highest(SPECIES_VAPOREON, SPECIES_KINGDRA, MOVE_SURF, MOVE_NONE), AI_EFFECTIVENESS_x0_25);
}

TEST("known bug: a neutral move of the user's own type gives 60, which is none of the constants")
{
    ASSERT_EQ(Highest(SPECIES_VAPOREON, SPECIES_SNORLAX, MOVE_SURF, MOVE_NONE), 60);
}

TEST("gives the highest value among the user's moves")
{
    ASSERT_EQ(Highest(SPECIES_PERSIAN, SPECIES_SNORLAX, MOVE_SURF, MOVE_BRICK_BREAK), AI_EFFECTIVENESS_x2);
    ASSERT_EQ(Highest(SPECIES_PERSIAN, SPECIES_SNORLAX, MOVE_BRICK_BREAK, MOVE_SURF), AI_EFFECTIVENESS_x2);
}

TEST("gives 0 if the user has no moves")
{
    ASSERT_EQ(Highest(SPECIES_PERSIAN, SPECIES_SNORLAX, MOVE_NONE, MOVE_NONE), 0);
}

TEST("known bug: thinks Ground moves work on Pokemon with Levitate")
{
    ASSERT_EQ(Highest(SPECIES_PERSIAN, SPECIES_UNOWN, MOVE_EARTHQUAKE, MOVE_NONE), AI_EFFECTIVENESS_x1);
}

TEST("resets the damage modifiers")
{
    SetUpSingleBattle();
    gDynamicBasePower = 200;
    gBattleStruct->dynamicMoveType = TYPE_FIRE;
    gBattleScripting.dmgMultiplier = 2;
    gCritMultiplier = 2;
    gMoveResultFlags = MOVE_RESULT_DOESNT_AFFECT_FOE; /* would turn the result into 0 */
    Script(0x30);
    RUN(Cmd_get_highest_type_effectiveness);
    ASSERT_EQ(RESULT, 60);
    ASSERT_EQ(gDynamicBasePower, 0);
    ASSERT_EQ(gBattleStruct->dynamicMoveType, 0);
    ASSERT_EQ(gBattleScripting.dmgMultiplier, 1);
    ASSERT_EQ(gCritMultiplier, 1);
}

TEST("looks at all four moves")
{
    SetUpSingleBattle();
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_SURF, MOVE_NONE, MOVE_NONE, MOVE_BRICK_BREAK);
    Script(0x30);
    RUN(Cmd_get_highest_type_effectiveness);
    ASSERT_EQ(RESULT, AI_EFFECTIVENESS_x2);
}
