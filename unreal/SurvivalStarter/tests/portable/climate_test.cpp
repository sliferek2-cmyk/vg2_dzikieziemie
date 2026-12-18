#include "../../Source/SurvivalStarter/SurvivalClimateModel.h"
#include <cassert>
#include <cstring>
#include <iostream>

/** Check calendar boundaries and original daily clock mapping. */
static void TestCalendar()
{
    const auto Start = SurvivalClimate::At(0.0);
    assert(Start.Year == 1 && Start.DayOfYear == 1 && Start.DayOfSeason == 1);
    assert(Start.Hour == 6.0 && !Start.Night);
    assert(Start.CurrentSeason == SurvivalClimate::Season::Summer);
    assert(SurvivalClimate::At(1440.0).Hour == 18.0);
    assert(SurvivalClimate::At(1440.0).Night);
    assert(SurvivalClimate::At(2880.0).DayOfYear == 2);
    assert(SurvivalClimate::At(2880.0 * 10).CurrentSeason == SurvivalClimate::Season::Autumn);
    assert(SurvivalClimate::At(2880.0 * 20).CurrentSeason == SurvivalClimate::Season::Winter);
    assert(SurvivalClimate::At(2880.0 * 30).CurrentSeason == SurvivalClimate::Season::Spring);
    assert(SurvivalClimate::At(2880.0 * 40).Year == 2);
}

/** Check bad clock values and exact six-hour weather intervals. */
static void TestBoundaries()
{
    assert(SurvivalClimate::At(-1.0).DayNumber == 1);
    assert(SurvivalClimate::At(NAN).DayNumber == 1);
    assert(SurvivalClimate::At(0.0).CurrentWeather == SurvivalClimate::Weather::Sun);
    assert(SurvivalClimate::At(719.0).CurrentWeather == SurvivalClimate::Weather::Sun);
    assert(SurvivalClimate::At(0.0).WeatherSecondsRemaining == 720.0);
    assert(SurvivalClimate::At(720.0).WeatherSecondsRemaining == 720.0);
}

/** Verify the reproducible weather sequence and identifiers across seasons. */
static void TestDeterministicWeather()
{
    for (std::uint32_t Slot = 0; Slot < 1000U; ++Slot)
        assert(SurvivalClimate::WeatherForSlot(Slot) == SurvivalClimate::WeatherForSlot(Slot));
    for (std::uint32_t Day = 20U; Day < 30U; ++Day)
    {
        bool Snow = false;
        for (std::uint32_t Part = 0U; Part < 4U; ++Part)
            Snow |= SurvivalClimate::WeatherForSlot(Day * 4U + Part) == SurvivalClimate::Weather::Snow;
        assert(Snow);
    }
    /** Fixed values measured from the original JavaScript climate.js weather algorithm. */
    struct Case { std::uint32_t Slot; SurvivalClimate::Weather Expected; };
    const Case Cases[] = {
        {0, SurvivalClimate::Weather::Sun}, {4, SurvivalClimate::Weather::Heat},
        {7, SurvivalClimate::Weather::Cloud}, {9, SurvivalClimate::Weather::Rain},
        {39, SurvivalClimate::Weather::Wind}, {80, SurvivalClimate::Weather::Snow},
        {81, SurvivalClimate::Weather::Sun}, {82, SurvivalClimate::Weather::Cloud},
        {83, SurvivalClimate::Weather::Snow}, {120, SurvivalClimate::Weather::Wind},
        {500, SurvivalClimate::Weather::Cloud}, {999, SurvivalClimate::Weather::Cloud}
    };
    for (const Case& Item : Cases)
        assert(SurvivalClimate::WeatherForSlot(Item.Slot) == Item.Expected);
    assert(std::fabs(SurvivalClimate::WeatherHash(0, 0) - 0.42703575268387794) < 1e-12);
    assert(std::fabs(SurvivalClimate::WeatherHash(123, 23) - 0.4320836041588336) < 1e-12);
    assert(std::strcmp(SurvivalClimate::SeasonId(SurvivalClimate::Season::Winter), "winter") == 0);
    assert(std::strcmp(SurvivalClimate::WeatherId(SurvivalClimate::Weather::Cloud), "cloud") == 0);
}

/** Run all isolated calendar and weather regression suites. */
int main()
{
    TestCalendar();
    TestBoundaries();
    TestDeterministicWeather();
    std::cout << "Survival climate portable tests: PASS\n";
    return 0;
}
