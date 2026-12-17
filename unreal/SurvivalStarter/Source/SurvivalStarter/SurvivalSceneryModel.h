#pragma once
#include <cstdint>
#include <cmath>

namespace SurvivalScenery
{
    /** Local visual weather modes; no change to authoritative forecast. */
    enum class Effect { Clear, Rain, Snow, Wind };
    struct Point { double X,Y,Z; };
    constexpr int GrassSamples=72, ParticleCount=96;
    /** Deterministic bounded pseudorandom unit value for geometry placement. */
    inline double Sample(std::uint32_t N,std::uint32_t Salt)
    {
        std::uint32_t X=N*747796405u+Salt*2891336453u+277803737u;
        X=((X>>((X>>28u)+4u))^X)*277803737u;
        return static_cast<double>((X>>22u)^X)/4294967296.;
    }
    /** Reserve an open starting circle, a trail and three cabin sites. */
    inline bool OpenGround(double X,double Y)
    {
        return X*X+Y*Y>180.*180. && std::abs(Y)>105. &&
            !(std::abs(std::abs(X)-1350.)<390. && std::abs(std::abs(Y)-620.)<360.);
    }
    /** Grass candidate positions in the local test area, independent of framerate. */
    inline Point Grass(int Index)
    {
        if(Index<0 || Index>=GrassSamples) return {0.,0.,0.};
        const auto I=static_cast<std::uint32_t>(Index);
        return {(Sample(I,1)-.5)*2200.,(Sample(I,2)-.5)*2200.,0.};
    }
    /** Repeats an animation phase without integration error or unbounded coordinates. */
    inline double Wrap(double V)
    {
        return std::isfinite(V)?V-std::floor(V):0.;
    }
    /** Computes a weather particle in a bounded viewer-relative volume. */
    inline Point Particle(int Index,double Seconds,Effect Type)
    {
        if(Type==Effect::Clear || Index<0 || Index>=ParticleCount) return {0.,0.,0.};
        const auto I=static_cast<std::uint32_t>(Index);
        const double Time=std::isfinite(Seconds)?Seconds:0.;
        const double Speed=Type==Effect::Rain?1.9:Type==Effect::Snow?.23:.12;
        const double Drift=Type==Effect::Wind?.8:Type==Effect::Snow?.12:.05;
        const double Z=(1.-Wrap(Sample(I,3)+Time*Speed))*800.;
        return {(Wrap(Sample(I,4)+Time*Drift)-.5)*1000.,(Sample(I,5)-.5)*1000.,Z-180.};
    }
}
