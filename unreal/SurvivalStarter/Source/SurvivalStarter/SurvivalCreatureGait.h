#pragma once
#include "SurvivalLegIK.h"
#include <array>

namespace SurvivalCreatureGait {
    /** One entry per leg, ordered front to back and left before right.
        Delay is a phase offset in cycles. Offsets and lift are in mesh units. */
    struct Limb {
        double Phase, SpanScale=1., LiftScale=1.;
    };

    /** A cyclic contact schedule, independent of bone names and the animation engine.
        Stance is the fraction of a cycle spent supporting the body. */
    template<std::size_t N> struct Pattern {
        double Stance;
        std::array<Limb,N> Legs;
    };

    inline constexpr Pattern<2> Biped{.5, {{{0.},{.5}}}};
    inline constexpr Pattern<4> Walk{.75, {{{0.},{.5},{.75},{.25}}}};
    inline constexpr Pattern<4> Trot{.5, {{{0.},{.5},{.5},{0.}}}};
    inline constexpr Pattern<6> Tripod{.5, {{{0.},{.5},{.5},{0.},{0.},{.5}}}};

    /** Distance per cycle keeps the planted foot stationary for a straight stride. */
    inline double CycleDistance(double HalfSpan, double Stance) {
        if (!(Stance>0. && Stance<1. && HalfSpan>0.) || !std::isfinite(HalfSpan)) return 0.;
        return 2.*HalfSpan/Stance;
    }

    /** Share one clock per actor. Replant after teleports or invalid samples. */
    inline double Advance(double Phase, double Travel, double HalfSpan, double Stance) {
        const double Cycle=CycleDistance(HalfSpan,Stance);
        if (!(Cycle>0. && Travel>=0. && Travel<=Cycle && Phase>=0. && Phase<1.)) return 0.;
        return std::fmod(Phase+Travel/Cycle,1.);
    }

    /** Return a local ankle target relative to the rest pose. Each leg can use
        its own lift. Use equal span scales on level ground to avoid stance drift. */
    template<std::size_t N>
    inline SurvivalLegIK::Step Target(const Pattern<N>& Schedule, std::size_t Index,
                                     double Phase, double HalfSpan, double Height) {
        const double Duty=Schedule.Stance;
        if (Index>=N || !(Phase>=0. && Phase<1.) || !(Height>=0.) ||
            !std::isfinite(Height) || CycleDistance(HalfSpan,Duty)<=0.) return {};
        const Limb& Leg=Schedule.Legs[Index];
        if (!(Leg.Phase>=0. && Leg.Phase<1. && Leg.SpanScale>0. && Leg.LiftScale>=0.) ||
            !std::isfinite(Leg.SpanScale*HalfSpan + Leg.LiftScale*Height)) return {};
        const double T=std::fmod(Phase+Leg.Phase,1.);
        const double Span=HalfSpan*Leg.SpanScale;
        if (Duty==.5) return SurvivalLegIK::Sample(T,false,Span,Height*Leg.LiftScale);
        if (T<=Duty) return {Span*(1.-2.*T/Duty),0.};
        // Hermite return matches the velocity of the stance at both endpoints.
        const double U=(T-Duty)/(1.-Duty);
        const double Slope=-2.*(1.-Duty)/Duty;
        const double Offset=-1.+Slope*U+(2.-Slope)*U*U*(3.-2.*U);
        return {Span*Offset,Height*Leg.LiftScale*16.*U*U*(1.-U)*(1.-U)};
    }
}
