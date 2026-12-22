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
    constexpr float DefaultFov = 90.f;

    /** Normal walking uses an optical zoom. Mouse pitch never changes the eye position. */
    inline float EyeZoom(float Angle,float Wheel)
    {
        if(!std::isfinite(Angle)) Angle=DefaultFov;
        const float Delta=std::isfinite(Wheel)?std::clamp(Wheel,-10.f,10.f):0.f;
        return std::clamp(Angle-5.f*Delta,65.f,105.f);
    }

    /** Bounds requested distance, with a safe fallback for non-finite values. */
    inline float ClampDistance(float Distance)
    {
        return std::isfinite(Distance) ? std::clamp(Distance, MinDistance, MaxDistance) : DefaultDistance;
    }

    /** Blend toward a short arm at a door without touching the player's zoom setting. */
    inline float DoorTarget(float Requested,float Distance)
    {
        const float T=std::clamp((Distance-85.f)/340.f,0.f,1.f);
        return 62.f+(ClampDistance(Requested)-62.f)*T*T*(3.f-2.f*T);
    }

    /** Limit frame-to-frame camera travel while crossing a doorway. */
    inline float DoorAdvance(float Current,float Requested,float Distance,float Dt)
    {
        if(!(Dt>0.f) || !std::isfinite(Dt)) return Current;
        const float Limit=std::min(Dt,.05f)*1150.f;
        const float Delta=DoorTarget(Requested,Distance)-Current;
        return Current+std::clamp(Delta*(1.f-std::exp(-Response*Dt)),-Limit,Limit);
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
