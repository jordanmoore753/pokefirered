#include "test.h"

static void Run(u16 species, u16 targetSpecies, u16 move, u8 effectiveness)
{
    SetUpSingleBattle();
    SetOpponentMon(0, species, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetPlayerMon(0, targetSpecies, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    AI_THINKING_STRUCT->moveConsidered = move;
    Script(0x31);
    Byte(effectiveness);
    Pointer(gJumpTarget);
    RUN(Cmd_if_type_effectiveness);
}

TEST("jumps if the considered move has exactly this effectiveness")
{
    Run(SPECIES_PERSIAN, SPECIES_SNORLAX, MOVE_SURF, AI_EFFECTIVENESS_x1);
    ASSERT_JUMPED();
    Run(SPECIES_PERSIAN, SPECIES_SNORLAX, MOVE_SURF, AI_EFFECTIVENESS_x2);
    ASSERT_CONTINUED();
    Run(SPECIES_PERSIAN, SPECIES_SNORLAX, MOVE_BRICK_BREAK, AI_EFFECTIVENESS_x2);
    ASSERT_JUMPED();
    Run(SPECIES_PERSIAN, SPECIES_GOLEM, MOVE_SURF, AI_EFFECTIVENESS_x4);
    ASSERT_JUMPED();
    Run(SPECIES_PERSIAN, SPECIES_GOLEM, MOVE_SURF, AI_EFFECTIVENESS_x2);
    ASSERT_CONTINUED();
    Run(SPECIES_PERSIAN, SPECIES_VAPOREON, MOVE_SURF, AI_EFFECTIVENESS_x0_5);
    ASSERT_JUMPED();
    Run(SPECIES_PERSIAN, SPECIES_KINGDRA, MOVE_SURF, AI_EFFECTIVENESS_x0_25);
    ASSERT_JUMPED();
    Run(SPECIES_PERSIAN, SPECIES_PIDGEOT, MOVE_EARTHQUAKE, AI_EFFECTIVENESS_x0);
    ASSERT_JUMPED();
}

TEST("is the same for moves of the user's own type")
{
    Run(SPECIES_VAPOREON, SPECIES_NINETALES, MOVE_SURF, AI_EFFECTIVENESS_x2);
    ASSERT_JUMPED();
    Run(SPECIES_VAPOREON, SPECIES_GOLEM, MOVE_SURF, AI_EFFECTIVENESS_x4);
    ASSERT_JUMPED();
    Run(SPECIES_VAPOREON, SPECIES_VAPOREON, MOVE_SURF, AI_EFFECTIVENESS_x0_5);
    ASSERT_JUMPED();
    Run(SPECIES_VAPOREON, SPECIES_KINGDRA, MOVE_SURF, AI_EFFECTIVENESS_x0_25);
    ASSERT_JUMPED();
}

TEST("known bug: a neutral move of the user's own type isn't recognized as x1")
{
    Run(SPECIES_VAPOREON, SPECIES_SNORLAX, MOVE_SURF, AI_EFFECTIVENESS_x1);
    ASSERT_CONTINUED();
}

TEST("known bug: thinks Ground moves work on Pokemon with Levitate")
{
    Run(SPECIES_PERSIAN, SPECIES_UNOWN, MOVE_EARTHQUAKE, AI_EFFECTIVENESS_x0);
    ASSERT_CONTINUED();
    Run(SPECIES_PERSIAN, SPECIES_UNOWN, MOVE_EARTHQUAKE, AI_EFFECTIVENESS_x1);
    ASSERT_JUMPED();
}

TEST("resets the damage modifiers")
{
    SetUpSingleBattle();
    gDynamicBasePower = 200;
    gBattleStruct->dynamicMoveType = TYPE_FIRE;
    gBattleScripting.dmgMultiplier = 2;
    gCritMultiplier = 2;
    gMoveResultFlags = MOVE_RESULT_DOESNT_AFFECT_FOE; /* would turn the result into x0 */
    AI_THINKING_STRUCT->moveConsidered = MOVE_SURF;
    Script(0x31);
    Byte(AI_EFFECTIVENESS_x1);
    Pointer(gJumpTarget);
    RUN(Cmd_if_type_effectiveness);
    ASSERT_JUMPED();
    ASSERT_EQ(gDynamicBasePower, 0);
    ASSERT_EQ(gBattleStruct->dynamicMoveType, 0);
    ASSERT_EQ(gBattleScripting.dmgMultiplier, 1);
    ASSERT_EQ(gCritMultiplier, 1);
}
