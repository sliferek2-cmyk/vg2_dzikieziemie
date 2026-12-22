#include "../../Source/SurvivalStarter/SurvivalLegIK.h"
#include <cassert>
#include <iostream>

using namespace SurvivalLegIK;

/** Verify both links at full fold, ordinary contact and beyond reach. */
static void CheckTriangle() {
    for (double D : {0., 4., 52., 85., 200.}) {
        for (double U : {39., 46.}) {
            const auto S = Solve(U, 42., D);
            assert(S.Reach > std::abs(U-42.) && S.Reach < U+42.);
            assert(std::abs(std::hypot(S.Along,S.Bend)-U)<1e-8);
            assert(std::abs(std::hypot(S.Reach-S.Along,S.Bend)-42.)<1e-8);
        }
    }
    assert(Solve(0.,42.,4.).Reach==0. && Solve(1.,2.,NAN).Reach==0.);
}

/** Check wrapping, reset and the two opposing swing peaks. */
static void CheckClock() {
    assert(Advance(.75,20.,20.)==0. && Advance(.3,500.,20.)==0.);
    assert(Advance(.2,0.,0.)==0. && Advance(.2,0.,20.)==.2);
    assert(Sample(.25,true,20.,8.).Lift==8. && Sample(.75,false,20.,8.).Lift==8.);
}

/** Drive a flat synthetic rig through repeated strides and recover world ankle coordinates. */
static void CheckTravel(double Span, double Height, int Frames) {
    double Phase=0., Root=0.;
    const double Delta=4.*Span/Frames;
    for (int I=0; I<Frames*10; ++I) {
        const auto L=Sample(Phase,false,Span,Height);
        const auto R=Sample(Phase,true,Span,Height);
        assert(L.Lift*R.Lift==0.);
        for (bool Right : {false,true}) {
            const auto Foot=Right?R:L;
            const double Down=80.-L.Offset*L.Offset/150.-Foot.Lift;
            const double D=std::hypot(Foot.Offset,Down);
            const auto S=Solve(42.,42.,D);
            assert(std::abs(S.Reach-D)<1e-8);
            const double World=Root+Foot.Offset*S.Reach/D;
            const auto Next=Sample(Advance(Phase,Delta,Span),Right,Span,Height);
            if (Foot.Lift==0. && Next.Lift==0.) assert(std::abs(World-Root-Delta-Next.Offset)<1e-7);
        }
        Root+=Delta;
        Phase=Advance(Phase,Delta,Span);
    }
}

/** Run unit and integrated gait tests at three sampling rates. */
int main() {
    CheckTriangle();
    CheckClock();
    for (int Frames : {24,60,121}) {
        CheckTravel(14.,5.,Frames);
        CheckTravel(19.,9.,Frames);
        CheckTravel(26.,15.,Frames);
        CheckTravel(31.,21.,Frames);
    }
    std::cout<<"120 synthetic gait cycles PASS\n";
}
