#pragma once
#include <cmath>
#include <algorithm>
/** Four territories share coordinates between scenery, encounters and the observation camera. */
namespace DzHabitat {
struct Site {int x,y;};
constexpr int FirstDen=60, FirstSpecies=64, Count=4;
constexpr Site Centre(int i){
    const int zone=23+i<25?23+i:i-2;
    return {(zone%5-2)*18000+4500,(zone/5-2)*18000+5100+(i%2?-3100:3100)};
}
/** Fade across an irregular treeline, preserving the original plains beyond the fringe. */
inline double Cover(int i,double x,double y){
    const auto c=Centre(i);
    const double r=std::hypot(x-c.x,y-c.y)+340*std::sin(x/810.)+290*std::cos(y/570.);
    return std::clamp((5650.-r)/1450.,0.,1.);
}
/** -1 denotes the ordinary valley. */
inline int At(double x,double y){
    for(int i=0;i<Count;++i){
        auto c=Centre(i);
        if(std::abs(x-c.x)<6400 && std::abs(y-c.y)<6400 && Cover(i,x,y)>.4)return i;
    }
    return -1;
}
}
