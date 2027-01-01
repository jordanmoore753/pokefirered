#include "test.h"

/* Gives the result flags. The effect of 100 damage is in gBattleMoveDamage. */
static u8 Calc(u16 species, u16 targetSpecies, u16 move)
{
    SetUpSingleBattle();
    SetOpponentMon(0, species, 50, move, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetPlayerMon(0, targetSpecies, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattleMoveDamage = 100;
    return TypeCalc(move, OPPONENT, PLAYER);
}

TEST("multiplies the damage by the effectiveness against both types")
{
    ASSERT_EQ(Calc(SPECIES_PERSIAN, SPECIES_SNORLAX, MOVE_SURF), 0);
    ASSERT_EQ(gBattleMoveDamage, 100);
    ASSERT_EQ(Calc(SPECIES_PERSIAN, SPECIES_NINETALES, MOVE_SURF), MOVE_RESULT_SUPER_EFFECTIVE);
    ASSERT_EQ(gBattleMoveDamage, 200);
    ASSERT_EQ(Calc(SPECIES_PERSIAN, SPECIES_GOLEM, MOVE_SURF), MOVE_RESULT_SUPER_EFFECTIVE);
    ASSERT_EQ(gBattleMoveDamage, 400);
    ASSERT_EQ(Calc(SPECIES_PERSIAN, SPECIES_KINGDRA, MOVE_SURF), MOVE_RESULT_NOT_VERY_EFFECTIVE);
    ASSERT_EQ(gBattleMoveDamage, 25);
    ASSERT_EQ(Calc(SPECIES_PERSIAN, SPECIES_GOLEM, MOVE_THUNDERBOLT), MOVE_RESULT_DOESNT_AFFECT_FOE);
    ASSERT_EQ(gBattleMoveDamage, 0);
}

TEST("adds half for moves of the user's own type")
{
    ASSERT_EQ(Calc(SPECIES_VAPOREON, SPECIES_SNORLAX, MOVE_SURF), 0);
    ASSERT_EQ(gBattleMoveDamage, 150);
    ASSERT_EQ(Calc(SPECIES_VAPOREON, SPECIES_GOLEM, MOVE_SURF), MOVE_RESULT_SUPER_EFFECTIVE);
    ASSERT_EQ(gBattleMoveDamage, 600);
}

TEST("Levitate sets the result, but leaves the damage as it is")
{
    ASSERT_EQ(Calc(SPECIES_PERSIAN, SPECIES_UNOWN, MOVE_EARTHQUAKE),
              MOVE_RESULT_MISSED | MOVE_RESULT_DOESNT_AFFECT_FOE);
    ASSERT_EQ(gBattleMoveDamage, 100);
}

TEST("Foresight lets Normal and Fighting moves hit Ghost types")
{
    ASSERT_EQ(Calc(SPECIES_VAPOREON, SPECIES_GENGAR, MOVE_TACKLE), MOVE_RESULT_DOESNT_AFFECT_FOE);
    gBattleMons[PLAYER].status2 = STATUS2_FORESIGHT;
    gBattleMoveDamage = 100;
    ASSERT_EQ(TypeCalc(MOVE_TACKLE, OPPONENT, PLAYER), 0);
    ASSERT_EQ(gBattleMoveDamage, 100);
}

TEST("Wonder Guard blocks attacks that aren't super effective")
{
    ASSERT_EQ(Calc(SPECIES_PERSIAN, SPECIES_SHEDINJA, MOVE_SURF), MOVE_RESULT_MISSED);
    ASSERT_EQ(Calc(SPECIES_PERSIAN, SPECIES_SHEDINJA, MOVE_EMBER), MOVE_RESULT_SUPER_EFFECTIVE);
}

TEST("Struggle ignores types")
{
    ASSERT_EQ(Calc(SPECIES_PERSIAN, SPECIES_GENGAR, MOVE_STRUGGLE), 0);
    ASSERT_EQ(gBattleMoveDamage, 100);
}
