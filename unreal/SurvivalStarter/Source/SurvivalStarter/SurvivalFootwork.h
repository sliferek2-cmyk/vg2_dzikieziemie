#pragma once
#include "SurvivalMelee.h"
#include "SurvivalFinisher.h"

namespace DzFoot {
struct Aim {
    int side=0,up=0;
    bool diagonal()const{return side && up;}
    bool chosen()const{return side || up;}
    DzFinish::Cut cut()const{
        using Cut=DzFinish::Cut;
        if(side)return side<0?Cut::Left:Cut::Right;
        return up>0?Cut::Up:up<0?Cut::Down:Cut::Auto;
    }
    const char* label()const{
        if(up>0)return side<0?"GÓRA LEWO":side>0?"GÓRA PRAWO":"GÓRA";
        if(up<0)return side<0?"DÓŁ LEWO":side>0?"DÓŁ PRAWO":"DÓŁ";
        return side<0?"LEWO":side>0?"PRAWO":"";
    }
};
inline Aim select(bool left,bool right,bool down,bool up){
    return {int(right)-int(left),int(up)-int(down)};
}
// One press edge per tap. Consume the pair even when energy or cooldown blocks the dodge.
struct Taps {
    float left[4]{};
    bool update(float dt,unsigned edges){
        bool quick=false;
        for(int i=0;i<4;i++){
            left[i]=std::max(0.f,left[i]-dt);
            if(edges&(1u<<i)){
                quick|=left[i]>0;
                left[i]=.26f;
            }
        }
        if(quick)*this={};
        return quick;
    }
};
// A paid step follows only the windup. Integrating a curve prevents overshoot.
struct Step {
    bool active=false;
    void start(DzCombat::Item w,bool requested,float& energy){
        active=requested && DzCombat::Stats(w).Reach>0 && energy>=8.f;
        if(active)energy-=8.f;
    }
    double travel(const DzCombat::Action& a,double dt){
        if(!active || a.Mode!=DzCombat::Phase::Windup || dt<=0)return 0;
        const double duration=DzCombat::Stats(a.Equipped).Contact;
        if(duration<=0)return 0;
        if(a.Time+dt>=duration)active=false;
        return 64.*(DzMelee::smooth((a.Time+dt)/duration)-DzMelee::smooth(a.Time/duration));
    }
};
inline bool canBreak(const DzCombat::Action& a){
    const auto stats=DzCombat::Stats(a.Equipped);
    return a.Mode==DzCombat::Phase::Idle ||
        (a.Mode==DzCombat::Phase::Recover && stats.Reach>0 && a.Time>=.55f*stats.Recovery);
}
// A diagonal travels less far sideways than a horizontal sweep.
inline bool inArc(Aim a,float forward,float right){
    return !a.diagonal() || std::abs(right)<=forward*1.1f;
}
inline DzMelee::Motion pose(DzCombat::Item w,DzCombat::Phase phase,double time,double sign,Aim aim){
    auto p=DzMelee::motion(w,phase,time,sign);
    if(!aim.chosen() || DzCombat::Stats(w).Reach<=0)return p;
    const auto kind=DzMelee::style(w);
    const bool jab=kind==DzMelee::Style::Thrust || kind==DzMelee::Style::Knife || kind==DzMelee::Style::Unarmed;
    const double arc=p.follow-p.load;
    const double scale=aim.diagonal()?.71:1.;
    const double across=aim.side*scale;
    const double vertical=aim.up*scale;
    p.y=(jab?11.:28.)*across*arc+(jab?2.:-12.)*p.hit;
    p.z=(jab?13.:28.)*vertical*arc+vertical*9.*p.hit;
    p.yaw=(jab?17.:60.)*across*arc+across*9.*p.hit;
    if(jab)p.pitch+=vertical*(15.*arc+6.*p.hit);
    else if(kind==DzMelee::Style::Staff)p.pitch=vertical*(34.*arc+8.*p.hit);
    else p.pitch=-52.*p.hit-59.*p.follow+vertical*(-56.*p.load+30.*p.follow+12.*p.hit);
    return p;
}
}
