#include "test.h"

bool8 HasSuperEffectiveMoveAgainstOpponents(bool8 noRng);

TEST("finds a super effective move in any slot")
{
    u32 i;

    SetUpSingleBattle();
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        memset(gBattleMons[OPPONENT].moves, 0, sizeof(gBattleMons[OPPONENT].moves));
        ASSERT_EQ(HasSuperEffectiveMoveAgainstOpponents(TRUE), FALSE);
        gBattleMons[OPPONENT].moves[i] = MOVE_BRICK_BREAK;
        gBattleMons[OPPONENT].pp[i] = 5;
        ASSERT_EQ(HasSuperEffectiveMoveAgainstOpponents(TRUE), TRUE);
    }
    ASSERT_RANDOM_CALLS(0);
}

TEST("neutral, resisted and ineffective moves don't count")
{
    SetUpSingleBattle();
    SetPlayerMon(0, SPECIES_SKARMORY, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_SURF, MOVE_TACKLE, MOVE_EARTHQUAKE, MOVE_GROWL);
    ASSERT_EQ(HasSuperEffectiveMoveAgainstOpponents(TRUE), FALSE);
}

TEST("with randomness, each super effective move is overlooked one time in ten")
{
    SetUpSingleBattle();
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_BRICK_BREAK, MOVE_TACKLE, MOVE_MACH_PUNCH, MOVE_NONE);

    SeedRandom1(10, 1);
    ASSERT_EQ(HasSuperEffectiveMoveAgainstOpponents(FALSE), TRUE);
    ASSERT_RANDOM_CALLS(1);
    SeedRandom2(10, 0, 10, 9);
    ASSERT_EQ(HasSuperEffectiveMoveAgainstOpponents(FALSE), TRUE);
    ASSERT_RANDOM_CALLS(2);
    SeedRandom2(10, 0, 10, 0);
    ASSERT_EQ(HasSuperEffectiveMoveAgainstOpponents(FALSE), FALSE);
}

TEST("in singles, only looks at the left position")
{
    SetUpDoubleBattle();
    gBattleTypeFlags = BATTLE_TYPE_TRAINER;
    SetPlayerMon(1, SPECIES_VAPOREON, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_THUNDERBOLT, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    ASSERT_EQ(HasSuperEffectiveMoveAgainstOpponents(TRUE), FALSE);
}

TEST("in doubles, looks at both of the player's Pokemon")
{
    SetUpDoubleBattle();
    SetPlayerMon(1, SPECIES_VAPOREON, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    CASE("super effective against the left one");
    gBattleMons[OPPONENT].moves[0] = MOVE_BRICK_BREAK;
    ASSERT_EQ(HasSuperEffectiveMoveAgainstOpponents(TRUE), TRUE);
    CASE("super effective against the right one");
    gBattleMons[OPPONENT].moves[0] = MOVE_THUNDERBOLT;
    ASSERT_EQ(HasSuperEffectiveMoveAgainstOpponents(TRUE), TRUE);
    CASE("the right one has the same random check");
    SeedRandom1(10, 1);
    ASSERT_EQ(HasSuperEffectiveMoveAgainstOpponents(FALSE), TRUE);
    SeedRandom1(10, 0);
    ASSERT_EQ(HasSuperEffectiveMoveAgainstOpponents(FALSE), FALSE);
    CASE("super effective against neither");
    gBattleMons[OPPONENT].moves[0] = MOVE_TACKLE;
    ASSERT_EQ(HasSuperEffectiveMoveAgainstOpponents(TRUE), FALSE);
}

TEST("ignores Pokemon that are absent from the field")
{
    SetUpDoubleBattle();
    SetPlayerMon(1, SPECIES_VAPOREON, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);

    gBattleMons[OPPONENT].moves[0] = MOVE_BRICK_BREAK;
    gAbsentBattlerFlags = gBitTable[PLAYER];
    ASSERT_EQ(HasSuperEffectiveMoveAgainstOpponents(TRUE), FALSE);

    gBattleMons[OPPONENT].moves[0] = MOVE_THUNDERBOLT;
    ASSERT_EQ(HasSuperEffectiveMoveAgainstOpponents(TRUE), TRUE);
    gAbsentBattlerFlags = gBitTable[PLAYER_2];
    ASSERT_EQ(HasSuperEffectiveMoveAgainstOpponents(TRUE), FALSE);
}

TEST("in doubles, checks every move slot against the right one too, even after an empty slot")
{
    SetUpDoubleBattle();
    SetPlayerMon(1, SPECIES_VAPOREON, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_NONE, MOVE_NONE, MOVE_NONE, MOVE_THUNDERBOLT);
    ASSERT_EQ(HasSuperEffectiveMoveAgainstOpponents(TRUE), TRUE);
}

TEST("known bug: counts a move that has no PP left, which keeps the Pokemon from switching")
{
    SetUpSingleBattle();
    SetOpponentMon(0, SPECIES_PERSIAN, 50, MOVE_BRICK_BREAK, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    gBattleMons[OPPONENT].pp[0] = 0;
    ASSERT_EQ(HasSuperEffectiveMoveAgainstOpponents(TRUE), TRUE);
}
