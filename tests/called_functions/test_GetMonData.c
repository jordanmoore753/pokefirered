/* These are the fields that the AI reads. */
#include "test.h"

TEST("reads the data the AI needs from a party member")
{
    struct Pokemon *mon = &gEnemyParty[1];

    SetUpSingleBattle();
    SetOpponentMonAbility2(1, SPECIES_GROWLITHE, 50, MOVE_EMBER, MOVE_BITE, MOVE_ROAR, MOVE_AGILITY);
    SetPartyHp(mon, 77);
    SetPartyStatus(mon, STATUS1_BURN);

    ASSERT_EQ(GetMonData(mon, MON_DATA_SPECIES), SPECIES_GROWLITHE);
    ASSERT_EQ(GetMonData(mon, MON_DATA_SPECIES_OR_EGG), SPECIES_GROWLITHE);
    ASSERT_EQ(GetMonData(mon, MON_DATA_ABILITY_NUM), 1);
    ASSERT_EQ(GetMonData(mon, MON_DATA_HP), 77);
    ASSERT_EQ(GetMonData(mon, MON_DATA_STATUS), STATUS1_BURN);
    ASSERT_EQ(GetMonData(mon, MON_DATA_MOVE1), MOVE_EMBER);
    ASSERT_EQ(GetMonData(mon, MON_DATA_MOVE2), MOVE_BITE);
    ASSERT_EQ(GetMonData(mon, MON_DATA_MOVE3), MOVE_ROAR);
    ASSERT_EQ(GetMonData(mon, MON_DATA_MOVE4), MOVE_AGILITY);
}

TEST("only SPECIES_OR_EGG reveals that a party member is an egg")
{
    SetUpSingleBattle();
    MakeEgg(&gEnemyParty[0]);
    ASSERT_EQ(GetMonData(&gEnemyParty[0], MON_DATA_SPECIES_OR_EGG), SPECIES_EGG);
    ASSERT_EQ(GetMonData(&gEnemyParty[0], MON_DATA_SPECIES), SPECIES_PERSIAN);
}

TEST("an empty slot has no species and no HP")
{
    SetUpSingleBattle();
    ASSERT_EQ(GetMonData(&gEnemyParty[5], MON_DATA_SPECIES_OR_EGG), SPECIES_NONE);
    ASSERT_EQ(GetMonData(&gEnemyParty[5], MON_DATA_HP), 0);
}
