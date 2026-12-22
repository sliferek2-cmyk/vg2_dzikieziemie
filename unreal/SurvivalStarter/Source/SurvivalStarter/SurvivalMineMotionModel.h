#pragma once
#include <algorithm>
#include <cmath>

namespace DzMineMotion {
/** One animation loop covers two ladder rungs; descent uses the same phase in reverse. */
inline double ClimbPhase(double travelledCm) {
    if(!std::isfinite(travelledCm))return 0;
    const double p=std::fmod(travelledCm,60.0);
    return (p<0?p+60:p)/60.0;
}
/** Winch rope dimensions computed from actual platform travel, not elapsed time. */
struct WinchPose { double CenterZ,Length,Angle; };
inline WinchPose Winch(double actualCm,double travel=3000.) {
    travel=travel==6000.?6000.:3000.;
    const double p=std::isfinite(actualCm)?std::clamp(actualCm,0.,travel):0.;
    const double top=travel+615;
    constexpr double roof=265,radius=45,pi=3.14159265358979323846;
    const double low=roof+p;
    return {(top+low)/2,top-low,std::fmod(p/radius*180/pi,360.)};
}
}
