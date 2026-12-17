#pragma once

#include <algorithm>
#include <cmath>

namespace SurvivalCameraZoom
{
    constexpr float MinDistance = 180.f;
    constexpr float MaxDistance = 650.f;
    constexpr float DefaultDistance = 340.f;
    constexpr float Step = 60.f;
    constexpr float Response = 12.f;

    /** Bounds requested distance, with a safe fallback for non-finite values. */
    inline float ClampDistance(float Distance)
    {
        return std::isfinite(Distance) ? std::clamp(Distance, MinDistance, MaxDistance) : DefaultDistance;
    }

    /** Positive mouse wheel input zooms in; negative zooms out. */
    inline float ApplyWheel(float Distance, float Wheel)
    {
        Distance = ClampDistance(Distance);
        if (!std::isfinite(Wheel)) return Distance;
        return ClampDistance(Distance - std::clamp(Wheel, -10.f, 10.f) * Step);
    }

    /** Exponentially approaches the requested distance without overshoot. */
    inline float Advance(float Current, float Target, float DeltaSeconds)
    {
        Current = ClampDistance(Current);
        Target = ClampDistance(Target);
        if (!std::isfinite(DeltaSeconds) || DeltaSeconds <= 0.f) return Current;
        if (std::abs(Current - Target) < 0.1f) return Target;
        return ClampDistance(Target + (Current - Target) * std::exp(-Response * DeltaSeconds));
    }
}
