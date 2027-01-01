#include "test.h"

static u32 Weather(u16 weather)
{
    gBattleWeather = weather;
    RESULT = 99;
    Script(0x36);
    RUN(Cmd_get_weather);
    ASSERT_CONTINUED();
    return RESULT;
}

TEST("gives the weather, whether it's temporary or permanent")
{
    SetUpSingleBattle();
    ASSERT_EQ(Weather(B_WEATHER_SUN_TEMPORARY), AI_WEATHER_SUN);
    ASSERT_EQ(Weather(B_WEATHER_SUN_PERMANENT), AI_WEATHER_SUN);
    ASSERT_EQ(Weather(B_WEATHER_RAIN_TEMPORARY), AI_WEATHER_RAIN);
    ASSERT_EQ(Weather(B_WEATHER_RAIN_PERMANENT), AI_WEATHER_RAIN);
    ASSERT_EQ(Weather(B_WEATHER_SANDSTORM_TEMPORARY), AI_WEATHER_SANDSTORM);
    ASSERT_EQ(Weather(B_WEATHER_SANDSTORM_PERMANENT), AI_WEATHER_SANDSTORM);
    ASSERT_EQ(Weather(B_WEATHER_HAIL_TEMPORARY), AI_WEATHER_HAIL);
}

TEST("known bug: in clear weather, keeps the last result, which may look like some weather")
{
    SetUpSingleBattle();
    ASSERT_EQ(Weather(0), 99);
}
