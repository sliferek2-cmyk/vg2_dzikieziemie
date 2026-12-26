#pragma once
#include "SurvivalForgeModel.h"

namespace DzForge {
// The handle lies along +Z. Each link has the same pitch, and lags a little
// farther behind the handle during the backswing and release.
inline Mesh chain(double load,double hit,double follow){
    Mesh m;
    constexpr Dye Steel=0x9caab5,Brass=0xe6b253,Iron=0x3f5060;
    m.rod({0,0,-12},{0,0,31},2.4,1.8,0x52291f);
    for(double z:{-12.,-8.,9.,13.,27.,30.})m.rod({0,0,z},{0,0,z+2},2.65,2.65,Brass);
    V last{0,0,32};
    for(int i=0;i<13;++i){
        const double t=double(i)/12.;
        const double tilt=(1.-load-hit-follow)*(1.12+.6*t)+load*(-1.32+t*.84)+hit*(-.66+t*.34)+follow*(.68+t*.48);
        const double bend=(load*.94+hit*.34+follow*.73)*t;
        const V axis{std::cos(tilt)*std::cos(bend),std::sin(bend),-std::sin(tilt)*std::cos(bend)};
        const V across=norm(cross(axis,{0,1,0}));
        const V width=i%2?across:cross(axis,across);
        const V mid=last+axis*4.;
        auto rim=[&](int n){const double a=Tau*n/10.;return mid+axis*(5.3*std::cos(a))+width*(2.9*std::sin(a));};
        for(int j=0;j<10;++j)m.rod(rim(j),rim(j+1),.84,.84,i%3?Steel:Brass,5);
        last=last+axis*8.;
    }
    const V up{0,0,1};
    m.rod(last-up*9,last,2,9,Iron);
    m.rod(last,last+up*9,9,2,Steel);
    m.rod(last-up*1.3,last+up*1.3,9.3,9.3,Brass);
    for(int j=0;j<6;++j){
        const V dir{std::cos(Tau*j/6),std::sin(Tau*j/6),0};
        m.rod(last+dir*7,last+dir*14,2.6,.24,Iron,5);
    }
    return m;
}
}
