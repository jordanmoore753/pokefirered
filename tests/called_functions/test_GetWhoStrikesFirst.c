/* The AI only calls this with ignoreChosenMoves set. */
#include "test.h"
#include "event_data.h"
#include "constants/flags.h"

#define FIRST 0
#define SECOND 1
#define SECOND_BY_CHANCE 2

static u8 WhoStrikesFirst(void)
{
    return GetWhoStrikesFirst(OPPONENT, PLAYER, TRUE);
}

static void SetUp(u16 opponentSpeed, u16 playerSpeed)
{
    SetUpSingleBattle();
    gBattleMons[OPPONENT].speed = opponentSpeed;
    gBattleMons[PLAYER].speed = playerSpeed;
}

TEST("the faster Pokemon goes first")
{
    SetUp(101, 100);
    ASSERT_EQ(WhoStrikesFirst(), FIRST);
    SetUp(99, 100);
    ASSERT_EQ(WhoStrikesFirst(), SECOND);
}

TEST("a tie is decided at random")
{
    SetUp(100, 100);
    SeedRandom1(2, 0);
    ASSERT_EQ(WhoStrikesFirst(), FIRST);
    SeedRandom1(2, 1);
    ASSERT_EQ(WhoStrikesFirst(), SECOND_BY_CHANCE);
}

TEST("takes stat stages into account")
{
    SetUp(100, 140);
    gBattleMons[OPPONENT].statStages[STAT_SPEED] = DEFAULT_STAT_STAGE + 1; /* 150 */
    ASSERT_EQ(WhoStrikesFirst(), FIRST);
    gBattleMons[PLAYER].statStages[STAT_SPEED] = DEFAULT_STAT_STAGE + 1; /* 210 */
    ASSERT_EQ(WhoStrikesFirst(), SECOND);
}

TEST("paralysis reduces speed to a quarter")
{
    SetUp(100, 26);
    gBattleMons[OPPONENT].status1 = STATUS1_PARALYSIS;
    ASSERT_EQ(WhoStrikesFirst(), SECOND);
    SetUp(100, 24);
    gBattleMons[OPPONENT].status1 = STATUS1_PARALYSIS;
    ASSERT_EQ(WhoStrikesFirst(), FIRST);
}

TEST("Swift Swim and Chlorophyll double speed in their weather")
{
    SetUp(60, 100);
    gBattleMons[OPPONENT].ability = ABILITY_SWIFT_SWIM;
    ASSERT_EQ(WhoStrikesFirst(), SECOND);
    gBattleWeather = B_WEATHER_RAIN_TEMPORARY;
    ASSERT_EQ(WhoStrikesFirst(), FIRST);
    gBattleMons[OPPONENT].ability = ABILITY_CHLOROPHYLL;
    ASSERT_EQ(WhoStrikesFirst(), SECOND);
    gBattleWeather = B_WEATHER_SUN_TEMPORARY;
    ASSERT_EQ(WhoStrikesFirst(), FIRST);
    gBattleMons[PLAYER].ability = ABILITY_CLOUD_NINE; /* suppresses the weather */
    ASSERT_EQ(WhoStrikesFirst(), SECOND);
}

TEST("Macho Brace halves speed")
{
    SetUp(100, 60);
    gBattleMons[OPPONENT].item = ITEM_MACHO_BRACE;
    ASSERT_EQ(WhoStrikesFirst(), SECOND);
}

TEST("Quick Claw can activate, depending on the random number of this turn")
{
    SetUp(10, 100);
    gBattleMons[OPPONENT].item = ITEM_QUICK_CLAW; /* 20% */
    gRandomTurnNumber = 0;
    ASSERT_EQ(WhoStrikesFirst(), FIRST);
    gRandomTurnNumber = 0xFFFF * 20 / 100;
    ASSERT_EQ(WhoStrikesFirst(), SECOND);
}

TEST("the player's third badge makes their Pokemon 10% faster")
{
    SetUp(105, 100);
    ASSERT_EQ(WhoStrikesFirst(), FIRST);
    FlagSet(FLAG_BADGE03_GET);
    ASSERT_EQ(WhoStrikesFirst(), SECOND);
}
