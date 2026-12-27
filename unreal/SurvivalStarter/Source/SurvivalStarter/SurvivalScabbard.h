#pragma once
#include "SurvivalCarry.h"
#include "SurvivalHarness.h"

namespace DzCarry {
inline DzHarness::Mesh leather(int style){
    using namespace DzHarness;
    Mesh m;
    const auto dims=sizing[style];
    const double a=dims.throat,b=dims.tip+4,w=dims.width;
    constexpr Dye hide=0x66371f,brass=0xc58b45,shadow=0x311a16;
    // Hollow mouth, rolled brass collar, stitched leather, capped chape.
    m.shell({0,0,a},{0,0,b},4.6,w,3.8,w*.74,hide,0,.24);
    m.shell({0,0,a},{0,0,a+5},4.12,w-.48,4.05,w-.54,shadow);
    for(double z:{a,a+3.,a+11.})m.rim({0,0,z},4.58,w,.51,brass);
    m.shell({0,0,b-6},{0,0,b+1},4.2,w*.82,3.8,w*.75,brass);
    m.oval({0,0,b},{3.95,w*.76,3.3},brass);
    for(double s:{-1.,1.}){
        m.cord([&](double v){return V{s*(4.7-.85*v),0,a+3+(b-a-9)*v};},.26,shadow,22);
        for(int i=0;i<3;i++)m.oval({s*4.68,0,a+5.+i*2.15},{.45,.75,.75},brass,8);
    }
    return m;
}
inline const DzHarness::Mesh& scabbard(int style){
    static const DzHarness::Mesh models[]={leather(0),leather(1),leather(2),leather(3)};
    return models[style];
}
}
