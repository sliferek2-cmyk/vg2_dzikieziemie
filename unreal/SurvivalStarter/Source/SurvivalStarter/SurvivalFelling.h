#pragma once
#include <algorithm>
#include <cmath>

namespace DzFelling {
    constexpr int Intervals=12;
    struct Contact { double Slope=0,Base=22; };
    struct Pose { double Angle,Start,Height; };

    /** Fit the trunk axis to the two end supports and lift it clear of intervening ground. */
    inline Contact Fit(const double (&Floor)[Intervals+1],double Length){
        const double Slope=std::clamp((Floor[Intervals]-Floor[0])/Length,-.86,.86);
        double H=Floor[0];
        for(int I=1;I<=Intervals;++I) H=std::max(H,Floor[I]-Length*Slope*I/Intervals);
        return {Slope,H+22.*std::sqrt(1.+Slope*Slope)};
    }
    /** Accelerate about the cut, release the base, then damp the tip after contact. */
    inline Pose Sample(Contact C,double Fraction){
        const double T=std::clamp(Fraction,0.,1.);
        const double U=std::min(T/.82,1.),V=std::clamp((U-.60)/.4,0.,1.);
        const double Release=V*V*(3.-2.*V);
        const double Bounce=(T>.82 && T<1.)?.063*std::sin((T-.82)*3.141592653589793/.18)*(1.-T)/.18:0.;
        return {(1.5707963267948966-std::atan(C.Slope))*U*U-Bounce,
                48.*Release,32.+(C.Base-32.)*Release};
    }
}
