#pragma once
#include <cmath>
#include <cstdint>

/** Portable deterministic calendar and weather rules from climate.js at main e1f600b. */
namespace SurvivalClimate
{
    constexpr double DaySeconds = 2880.0;
    constexpr double WeatherSeconds = DaySeconds / 4.0;
    constexpr int DaysPerSeason = 10;
    constexpr int DaysPerYear = 40;

    /** Original summer-first season ordering. */
    enum class Season { Summer, Autumn, Winter, Spring };
    /** Original weather variants. */
    enum class Weather { Sun, Rain, Snow, Wind, Cloud, Heat };

    /** Full calendar snapshot at an elapsed simulation time. */
    struct Snapshot
    {
        int Year;
        int DayOfYear;
        int DayOfSeason;
        int DayNumber;
        double Hour;
        double WeatherSecondsRemaining;
        bool Night;
        Season CurrentSeason;
        Weather CurrentWeather;
    };

    /** Bound invalid or huge elapsed times to safe game-year values. */
    inline double SafeSeconds(double Seconds)
    {
        return std::isfinite(Seconds) && Seconds > 0.0
            ? std::fmin(Seconds, DaySeconds * DaysPerYear * 1000.0) : 0.0;
    }

    /** Reproduce the original JavaScript imul-based 32-bit weather hash. */
    inline double WeatherHash(std::uint32_t Number, std::uint32_t Salt)
    {
        std::uint32_t Hash = Number ^ ((Salt + 1U) * 0x9e3779b1U);
        Hash = (Hash ^ (Hash >> 16U)) * 0x7feb352dU;
        Hash = (Hash ^ (Hash >> 15U)) * 0x846ca68bU;
        return static_cast<double>(Hash ^ (Hash >> 16U)) / 4294967296.0;
    }

    /** Convert a day index to the original ten-day season. */
    inline Season SeasonForDay(std::uint64_t Day)
    {
        return static_cast<Season>((Day % DaysPerYear) / DaysPerSeason);
    }

    /** Select a reproducible six-hour weather episode with the original thresholds. */
    inline Weather WeatherForSlot(std::uint32_t Slot)
    {
        const std::uint32_t Day = Slot / 4U;
        const std::uint32_t Part = Slot % 4U;
        const std::uint32_t DayInYear = Day % DaysPerYear;
        const Season CurrentSeason = SeasonForDay(Day);
        if (DayInYear == 0U) return Weather::Sun;
        const std::uint32_t DrySlot = static_cast<std::uint32_t>(WeatherHash(Day, 11U) * 4.0);
        const double Pick = WeatherHash(Slot, 23U);
        if (CurrentSeason == Season::Summer && DayInYear % 4U == 0U)
            return Pick < 0.22 ? Weather::Heat : Weather::Sun;
        if (CurrentSeason == Season::Winter && Part == (DrySlot + 2U) % 4U)
            return Weather::Snow;
        if (Part == DrySlot)
            return Pick < 0.55 ? Weather::Sun : Pick < 0.85 ? Weather::Cloud : Weather::Wind;
        switch (CurrentSeason)
        {
        case Season::Summer:
            return Pick < 0.54 ? Weather::Sun : Pick < 0.72 ? Weather::Cloud :
                Pick < 0.89 ? Weather::Rain : Pick < 0.96 ? Weather::Heat : Weather::Wind;
        case Season::Autumn:
            return Pick < 0.20 ? Weather::Sun : Pick < 0.43 ? Weather::Cloud :
                Pick < 0.83 ? Weather::Rain : Weather::Wind;
        case Season::Winter:
            return Pick < 0.17 ? Weather::Sun : Pick < 0.37 ? Weather::Cloud :
                Pick < 0.89 ? Weather::Snow : Weather::Wind;
        case Season::Spring:
            return Pick < 0.33 ? Weather::Sun : Pick < 0.54 ? Weather::Cloud :
                Pick < 0.84 ? Weather::Rain : Weather::Wind;
        }
        return Weather::Sun;
    }

    /** Return deterministic clock, day, season and weather values without Unreal. */
    inline Snapshot At(double ElapsedSeconds)
    {
        const double Time = SafeSeconds(ElapsedSeconds);
        const std::uint64_t Day = static_cast<std::uint64_t>(Time / DaySeconds);
        const double DayFraction = std::fmod(Time, DaySeconds);
        const std::uint32_t Slot = static_cast<std::uint32_t>(Time / WeatherSeconds);
        const double Hour = std::fmod(6.0 + DayFraction * 24.0 / DaySeconds, 24.0);
        return {
            static_cast<int>(Day / DaysPerYear) + 1,
            static_cast<int>(Day % DaysPerYear) + 1,
            static_cast<int>((Day % DaysPerYear) % DaysPerSeason) + 1,
            static_cast<int>(Day) + 1,
            Hour,
            WeatherSeconds - std::fmod(Time, WeatherSeconds),
            Hour < 6.0 || Hour >= 18.0,
            SeasonForDay(Day),
            WeatherForSlot(Slot)
        };
    }

    /** Return stable source identifiers used in climate.js. */
    inline const char* SeasonId(Season Value)
    {
        switch (Value)
        {
        case Season::Summer: return "summer";
        case Season::Autumn: return "autumn";
        case Season::Winter: return "winter";
        case Season::Spring: return "spring";
        }
        return "summer";
    }

    /** Return original lowercase weather identifiers. */
    inline const char* WeatherId(Weather Value)
    {
        switch (Value)
        {
        case Weather::Sun: return "sun";
        case Weather::Rain: return "rain";
        case Weather::Snow: return "snow";
        case Weather::Wind: return "wind";
        case Weather::Cloud: return "cloud";
        case Weather::Heat: return "heat";
        }
        return "sun";
    }
}
