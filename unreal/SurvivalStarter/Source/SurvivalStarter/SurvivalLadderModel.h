#pragma once
#include <algorithm>
#include <cmath>

namespace DzLadder {
/** Local coordinates in centimetres; both R11 shaft lengths share the same spacing. */
inline constexpr double Height=3000, Spacing=600, Speed=110, FootGap=5, DockTolerance=18;
/** Return a reachable landing index or -1 between landings. */
inline bool ValidHeight(double height) { return height==Height||height==6000; }
/** Return a reachable landing index for the selected shaft. */
inline int Dock(double z,double height=Height) {
    if(!ValidHeight(height)||!std::isfinite(z)||z < -DockTolerance||z > height+DockTolerance) return -1;
    const int i=static_cast<int>(std::round(z/Spacing));
    return std::abs(z-i*Spacing)<=DockTolerance?i:-1;
}
/** Strict entry on the east approach, from a standing, grounded pawn. */
inline bool CanMount(double x,double y,double feet,bool grounded,bool standing,double height=Height) {
    return grounded&&standing&&std::isfinite(x)&&std::isfinite(y)&&
        x>=125&&x<=185&&std::abs(y)<=20&&Dock(feet-FootGap,height)>=0;
}
/** Portable climb state: stop automatically at each landing until input is released/reversed. */
struct State {
    double Pos=0;
    int Latch=0;
    double MaxHeight=Height;
    /** Initialize only at a valid landing. */
    bool Begin(int dock,double height=Height) {
        if(!ValidHeight(height)||dock<0||dock>height/Spacing)return false;
        MaxHeight=height;
        Pos=dock*Spacing;Latch=0;return true;
    }
    /** Compute a bounded proposed position, without committing collision results. */
    double Advance(double axis,double dt) {
        if(!std::isfinite(axis)||!std::isfinite(dt)||dt<=0)return Pos;
        const int dir=axis>.1?1:axis<-.1?-1:0;
        if(!dir){Latch=0;return Pos;}
        if(dir==Latch)return Pos;
        Latch=0;
        const double target=dir>0?std::min(MaxHeight,(std::floor(Pos/Spacing)+1)*Spacing):
            std::max(0.,(std::ceil(Pos/Spacing)-1)*Spacing);
        return Pos+dir*std::min(std::abs(target-Pos),Speed*std::min(dt,.1)*std::min(std::abs(axis),1.));
    }
    /** Accept only an actual swept movement along the requested segment. */
    bool Confirm(double desired,double actual) {
        if(!std::isfinite(desired)||!std::isfinite(actual)||desired<0||desired>MaxHeight||
           actual<std::min(Pos,desired)-.02||actual>std::max(Pos,desired)+.02)return false;
        const int dir=desired>Pos?1:desired<Pos?-1:0;
        Pos=std::clamp(actual,std::min(Pos,desired),std::max(Pos,desired));
        const int dock=Dock(Pos,MaxHeight);
        if(dir&&dock>=0&&std::abs(Pos-dock*Spacing)<.01&&std::abs(Pos-desired)<.02){
            Pos=dock*Spacing;Latch=dir;
        }
        return true;
    }
};
}
