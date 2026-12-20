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
        const bool Snow=Type==Effect::Snow, Rain=Type==Effect::Rain;
        const double Speed=(Rain?1.6:Snow?.137:.09)*(.69+.62*Sample(I,6));
        const double Drift=(Rain?.105:Snow?.054:.66)*(.77+.46*Sample(I,7));
        const double Phase=Sample(I,8)*6.283185307+Time*(.87+.85*Sample(I,9));
        const double Wave=Snow?.026:Rain?.002:.014;
        const double Z=(1.-Wrap(Sample(I,3)+Time*Speed))*800.;
        return {(Wrap(Sample(I,4)+Time*Drift+Wave*std::sin(Phase))-.5)*1000.,
                (Wrap(Sample(I,5)+Wave*std::cos(Phase*.82))-.5)*1000.,Z-180.};
    }

    /** Plane dimensions in cm. Fade near the lens to avoid giant flakes on the screen. */
    inline Point ParticleSize(int Index,Effect Type,double Distance)
    {
        if(Type==Effect::Clear || Index<0 || Index>=ParticleCount || !std::isfinite(Distance) || Distance<=52.)
            return {0.,0.,0.};
        const double Near=Distance>=145.?1.:(Distance-52.)/93.;
        const auto I=static_cast<std::uint32_t>(Index);
        const double Size=(.58+.88*Sample(I,10))*Near;
        if(Type==Effect::Snow) return {2.75*Size,2.75*Size,1.};
        if(Type==Effect::Rain) return {.93*Size,18.*Size,1.};
        return {24.*Size,3.8*Size,1.};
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
