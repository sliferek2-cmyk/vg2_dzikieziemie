#include "SurvivalCreatureGait.h"
#include <cassert>
#include <iostream>

using namespace SurvivalCreatureGait;

/** Exercise invalid inputs, asymmetric lift and wraparound. */
static void CheckInputs() {
    assert(CycleDistance(30.,.75)==80. && CycleDistance(5.,1.)==0.);
    assert(Advance(.75,20.,10.,.5)==.25 && Advance(0.,41.,10.,.5)==0.);
    assert(Advance(.2,NAN,10.,.5)==0. && Advance(.2,-1.,10.,.5)==0.);
    assert(Target(Biped,2,0.,20.,5.).Offset==0.);
    auto custom=Walk;
    custom.Legs[0].LiftScale=2.;
    assert(Target(custom,0,.875,14.,8.).Lift==16.);
    custom.Stance=0.;
    assert(Target(custom,0,.875,14.,8.).Lift==0.);
}

/** Compare every frame of the R1 preview, including reversed movement and strafing. */
static void CheckR1() {
    const double Span[]={19.,26.,31.,14.}, Lift[]={9.,15.,21.,5.};
    const double Lean[]={.05,.14,.21,.33}, Bend[]={.33,.81,1.05,.48};
    const int Frames[]={30,24,20,36};
    for (int G=0;G<4;++G) for (int I=0;I<Frames[G];++I) {
        const double P=double(I)/Frames[G];
        for (int J=0;J<2;++J) {
            const auto Old=SurvivalLegIK::Sample(P,J==1,Span[G],Lift[G]);
            const auto New=Target(Biped,J,P,Span[G],Lift[G]);
            assert(Old.Offset==New.Offset && Old.Lift==New.Lift);
        }
        const double X=Target(Biped,0,P,Span[G],Lift[G]).Offset;
        const auto A=SurvivalLegIK::CounterSwing(X,1.,Lean[G],Bend[G]);
        const auto B=SurvivalLegIK::CounterSwing(X,-1.,Lean[G],Bend[G]);
        assert(A.LeftArm==B.RightArm && A.RightArm==-A.LeftArm);
        assert(std::abs(A.LeftForearm-(Bend[G]-X*.0235))<1e-10);
        assert(A.Lean==Lean[G] && std::abs(A.Twist+X*.0025)<1e-10);
        assert(SurvivalLegIK::CounterSwing(X,0.,Lean[G],Bend[G]).LeftArm==0.);
    }
}

/** Integrate displacement, contact schedule and two-link reach over ten cycles. */
template<std::size_t N>
static void CheckTravel(const Pattern<N>& Schedule, int Support) {
    const double Delta=CycleDistance(18.,Schedule.Stance)/120.;
    double P=.003;
    for (int I=0;I<1200;++I) {
        const double Next=Advance(P,Delta,18.,Schedule.Stance);
        int Planted=0;
        for (std::size_t J=0;J<N;++J) {
            const auto A=Target(Schedule,J,P,18.,10.);
            const auto B=Target(Schedule,J,Next,18.,10.);
            assert(A.Lift>=0. && A.Lift<=10.00001);
            if (A.Lift==0.) {
                ++Planted;
                if (B.Lift==0.) assert(std::abs(A.Offset-B.Offset-Delta)<1e-8);
            }
            const double D=std::hypot(65.-A.Lift,A.Offset);
            const auto S=SurvivalLegIK::Solve(36.,35.,D);
            assert(std::abs(S.Reach-D)<1e-8);
            assert(std::abs(std::hypot(S.Along,S.Bend)-36.)<1e-8);
        }
        assert(Planted==Support);
        P=Next;
    }
}

/** Check all bundled patterns and the existing humanoid trajectory. */
int main() {
    CheckInputs();
    CheckR1();
    CheckTravel(Biped,1);
    CheckTravel(Walk,3);
    CheckTravel(Trot,2);
    CheckTravel(Tripod,3);
    std::cout<<"R1 parity and 40 creature gait cycles PASS\n";
}
