#include "../../Source/SurvivalStarter/SurvivalMentorTour.h"
#include <cassert>
#include <cmath>

int main()
{
    using namespace SurvivalMentor;
    Tour T;
    T.Update(.01,272.,true,false);
    assert(T.Action==Task::Welcome);
    for(int I=0;I<70;++I) T.Update(1./30.,272.,true,false);
    assert(T.Action==Task::Travel && T.Next()==1);
    T.Update(.01,200.,false,false);
    assert(T.Action==Task::Talk);
    for(int I=0;I<240;++I) T.Update(1./30.,182.,true,false);
    assert(T.Action==Task::Talk);
    T.Greet();
    for(int I=0;I<100;++I) T.Update(1./30.,380.,false,false);
    assert(T.Action==Task::Talk);
    for(int I=0;I<30;++I) T.Update(1./30.,380.,false,false);
    assert(T.Action==Task::Travel && T.Next()==1);
    T.Arrive(1);
    T.Update(.3,450.,false,false);
    assert(T.Next()==2);
    T.Reverse();
    assert(T.Next()==1);
    T.Arrive(1);
    T.Update(.3,300.,false,false);
    assert(T.Next()==0);
    for(bool Short:{false,true}){
        Tour Loop;
        for(int I=0;I<400;++I){
            Loop.Update(5.,300.,false,Short);
            assert(Loop.Next()>=0 && Loop.Next()<=(Short?2:4));
            Loop.Arrive(Loop.Next());
            Loop.Update(.1,300.,false,Short);
            if(Loop.Stop==2) assert(Loop.Action==Task::Inspect);
        }
    }
    for(int I=0;I<1060;++I){
        const double D=I*.1;
        const auto Foot=Step(D);
        for(double Weight:{0.,.25,.5,.75,1.}){
            const auto Drop=HipDrop(D,Weight);
            const auto Leg=SolveLeg(Foot,Weight,Drop);
            const double X=-40.*(std::sin(Leg.Thigh)+std::sin(Leg.Shin));
            const double Z=80.+Drop-40.*(std::cos(Leg.Thigh)+std::cos(Leg.Shin));
            assert(std::abs(X-Weight*Foot.Forward)<.01 && std::abs(Z-Weight*Foot.Lift)<.01);
        }
        assert(std::abs(Foot.Forward)<=26.51 && Foot.Lift>=0. && Foot.Lift<=9.);
        if(D<=53.) assert(Foot.Lift==0. && std::abs(Foot.Forward+D-26.5)<.001);
        assert(std::abs(Step(D+106.).Forward-Foot.Forward)<.001);
    }
}
