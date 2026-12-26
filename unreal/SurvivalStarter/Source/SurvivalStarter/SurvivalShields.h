#pragma once
#include "SurvivalArcheryModel.h"

namespace DzForge {
// Radius of the rim in the YZ plane. Start at the top, progress clockwise.
inline V shieldEdge(int r,double angle){
    const double y=std::sin(angle),z=std::cos(angle);
    const auto wave=[&](int count){return std::cos(count*angle);};
    const auto roundCorner=[](double x){return std::copysign(std::sqrt(std::abs(x)),x);};
    const V ray{0,y,z};
    switch(r){
    case 0:return ray*(25+2*wave(5));
    case 1:return {0,26*y*(1+.38*z),34*z};
    case 2:return ray*(27+2.6*wave(12));
    case 3:return V{0,31*y,27*z}*(1+.09*wave(4));
    case 4:return {0,23*roundCorner(y),31*roundCorner(z)};
    case 5:return {0,27*y*(1+.26*z),33*z-6*std::pow(z,14)};
    case 6:return ray*(28+4*wave(6));
    case 7:return V{0,28*y,39*z}*(1./(std::abs(y)+std::abs(z)));
    case 8:return ray*(28+5*std::pow(.5+.5*wave(9),4));
    default:return {0,31*roundCorner(y),30*roundCorner(z)+8*y*y-6*std::pow(z,12)};
    }
}
inline Mesh shield(int r){
    Mesh m;
    if(r<0 || r>=10)return m;
    const auto p=Sets[r];
    constexpr int n=72;
    for(int i=0;i<n;++i){
        const V a=shieldEdge(r,Tau*i/n),b=shieldEdge(r,Tau*(i+1)/n);
        auto band=[&](double u,double x,double v,double h,Dye tint){
            const V start{x,0,0},end{h,0,0};
            m.quad(a*u+start,b*u+start,b*v+end,a*v+end,tint);
        };
        band(1,-2,1,1,p.cloth);
        band(1,1,.94,3,p.edge);
        band(.94,3,.84,3,p.cloth);
        band(.84,3,.79,2,p.edge);
        m.tri({4,0,0},a*.79+V{2,0,0},b*.79+V{2,0,0},p.base);
        m.tri({-2,0,0},b+V{-2,0,0},a+V{-2,0,0},p.cloth);
        if(i%6==0)m.rod(a*.89+V{3,0,0},a*.89+V{4,0,0},1,.65,p.stone,6);
    }
    for(double side:{-1.,1.}){
        m.rod({-2,-14,side*10},{-2,14,side*10},1.6,1.6,p.base);
        m.rod({-2,0,side*10},{-9,0,side*8},1.6,1.5,p.edge);
    }
    m.rod({-9,0,-8},{-9,0,8},1.5,1.5,0x623620);
    m.rod({3,0,0},{5,0,0},11,10,p.edge,24);
    m.rod({5,0,0},{5.5,0,0},9,9,p.cloth,24);
    crest(m,r,{6,0,0},r==7?1.65:2.);
    return m;
}
}
