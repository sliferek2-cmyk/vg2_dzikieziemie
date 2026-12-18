#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../SurvivalClimateModel.h"

/** Confirm a game day starts at dawn and reaches night after 24 real minutes. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalClimateClockTest, "SurvivalStarter.Climate.Clock", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FSurvivalClimateClockTest::RunTest(const FString& Parameters)
{
    const auto Dawn = SurvivalClimate::At(0.0);
    const auto Night = SurvivalClimate::At(1440.0);
    TestEqual(TEXT("Starts at 06:00"), Dawn.Hour, 6.0);
    TestFalse(TEXT("Dawn is daytime"), Dawn.Night);
    TestTrue(TEXT("18:00 is night"), Night.Night);
    TestEqual(TEXT("48-minute day"), SurvivalClimate::At(2880.0).DayNumber, 2);
    return true;
}

/** Confirm the forty-day calendar changes seasons every ten days. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalClimateSeasonTest, "SurvivalStarter.Climate.Seasons", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FSurvivalClimateSeasonTest::RunTest(const FString& Parameters)
{
    TestTrue(TEXT("Autumn at day 11"), SurvivalClimate::At(10.0 * 2880.0).CurrentSeason == SurvivalClimate::Season::Autumn);
    TestTrue(TEXT("Winter at day 21"), SurvivalClimate::At(20.0 * 2880.0).CurrentSeason == SurvivalClimate::Season::Winter);
    TestTrue(TEXT("Spring at day 31"), SurvivalClimate::At(30.0 * 2880.0).CurrentSeason == SurvivalClimate::Season::Spring);
    TestEqual(TEXT("New year after 40 days"), SurvivalClimate::At(40.0 * 2880.0).Year, 2);
    return true;
}

/** Match reference episodes from the original JavaScript world simulator. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalClimateWeatherTest, "SurvivalStarter.Climate.Weather", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FSurvivalClimateWeatherTest::RunTest(const FString& Parameters)
{
    TestTrue(TEXT("First summer is sunny"), SurvivalClimate::WeatherForSlot(0) == SurvivalClimate::Weather::Sun);
    TestTrue(TEXT("Early heat episode"), SurvivalClimate::WeatherForSlot(4) == SurvivalClimate::Weather::Heat);
    TestTrue(TEXT("Autumn rain case"), SurvivalClimate::WeatherForSlot(9) == SurvivalClimate::Weather::Rain);
    TestTrue(TEXT("Winter snow case"), SurvivalClimate::WeatherForSlot(80) == SurvivalClimate::Weather::Snow);
    return true;
}
#endif
