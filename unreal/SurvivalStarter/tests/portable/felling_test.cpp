#include "../../Source/SurvivalStarter/SurvivalFelling.h"
#include <cassert>
#include <cmath>
#include <iostream>

int main(){
    using namespace DzFelling;
    double Ground[Intervals+1]={};
    for(double Incline : {-.5,0.,.36}){
        for(int I=0;I<=Intervals;++I) Ground[I]=Incline*20.*I;
        const auto C=Fit(Ground,240.);
        assert(std::abs(C.Slope-Incline)<1e-6);
        const auto A=Sample(C,0.),B=Sample(C,.4),D=Sample(C,1.);
        assert(A.Angle==0 && A.Start==0 && A.Height==32);
        assert(B.Angle>0 && B.Angle<D.Angle && D.Start==48);
        assert(std::abs(std::cos(D.Angle)-Incline*std::sin(D.Angle))<1e-6);
        assert(Sample(C,.87).Angle<D.Angle);
        assert(Sample(C,1.3).Angle==D.Angle);
        Ground[5]+=27.;
        const auto Raised=Fit(Ground,240.);
        for(int I=0;I<=Intervals;++I)
            assert(Raised.Base+20.*I*Raised.Slope-Ground[I]>=21.999);
    }
    std::cout<<"Log support: downhill / level / uphill / obstacle / rebound OK\n";
}
