#pragma once
#include <cstdint>
#include <cmath>

namespace SurvivalScenery
{
    struct Point { double X,Y,Z; };
    /** Identify the signed height axis of a foot-pivoted pine, ignoring ambiguous bounds. */
    inline Point PineUp(Point Center, Point Half)
    {
        if(Half.X>Half.Y && Half.X>Half.Z && std::abs(Center.X)>.65*Half.X)
            return {Center.X>0?1.:-1.,0.,0.};
        if(Half.Y>Half.X && Half.Y>Half.Z && std::abs(Center.Y)>.65*Half.Y)
            return {0.,Center.Y>0?1.:-1.,0.};
        return {0.,0.,Center.Z<-.65*Half.Z?-1.:1.};
    }
    /** Local visual weather modes; no change to authoritative forecast. */
    enum class Effect { Clear, Rain, Snow, Wind };
    constexpr int GrassSamples=72, ParticleCount=720;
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

    /** Local centres, half sizes and roof roll in centimetres and degrees. */
    struct CabinPart { double X,Y,Z,HX,HY,HZ,Roll; };
    // The west entrance is 130 cm wide and 220 cm high.
    inline constexpr CabinPart Cabin[]={
        {0,-206,140,271,11,140,0},{0,206,140,271,11,140,0},
        {260,0,140,11,195,140,0},
        {-260,-130,140,11,65,140,0},{-260,130,140,11,65,140,0},
        {-260,0,250,11,65,30,0},
        {0,0,300,262,165,20,0},{0,0,340,262,115,20,0},
        {0,0,380,262,60,20,0},
        {0,-129,343,310,165,12,-37},{0,129,343,310,165,12,37}
    };
}
