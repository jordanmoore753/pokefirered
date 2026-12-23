#include "test.h"

TEST("compares the low byte of the personality with the species' gender ratio")
{
    /* One in eight Snorlax is female. */
    ASSERT_EQ(GetGenderFromSpeciesAndPersonality(SPECIES_SNORLAX, 30), MON_FEMALE);
    ASSERT_EQ(GetGenderFromSpeciesAndPersonality(SPECIES_SNORLAX, 31), MON_MALE);
    ASSERT_EQ(GetGenderFromSpeciesAndPersonality(SPECIES_SNORLAX, 0xFFFFFF00), MON_FEMALE);
}

TEST("some species always have the same gender, or none")
{
    ASSERT_EQ(GetGenderFromSpeciesAndPersonality(SPECIES_CHANSEY, 255), MON_FEMALE);
    ASSERT_EQ(GetGenderFromSpeciesAndPersonality(SPECIES_TAUROS, 0), MON_MALE);
    ASSERT_EQ(GetGenderFromSpeciesAndPersonality(SPECIES_STARMIE, 0), MON_GENDERLESS);
}
