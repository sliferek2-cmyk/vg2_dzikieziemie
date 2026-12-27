#pragma once
#include "SurvivalMelee.h"

namespace DzWrist {
struct Pose {
    double turn=0,pressure=1,hook=0,open=0;
    bool stringHand=false;
    double shaftGrip=0;
    double finger(int j)const{
        constexpr double slack[]={.055,.019,.042,.105};
        return 1.-slack[j]*(1.-pressure);
    }
};
inline Pose melee(DzMelee::Style style,double load,double hit,double follow,double side,bool support){
    using S=DzMelee::Style;
    Pose p;
    const bool heavy=style==S::Chop || style==S::Smash;
    const bool shaft=style==S::Staff || style==S::Thrust;
    const double squeeze=heavy?.58:shaft?.31:.21;
    p.pressure=std::clamp(squeeze+(1.-squeeze)*(.76*load+hit+.28*follow),0.,1.);
    if(support){
        p.turn=7*load-9*hit+4*follow;
        p.pressure*=1.-.52*hit;
    }else if(shaft)p.turn=-8*load+14*hit+6*follow;
    else if(heavy)p.turn=10*load-5*hit-14*follow;
    else if(style==S::Knife)p.turn=-5*load+8*hit+3*follow;
    else if(style==S::Flail || style==S::Hatchet)p.turn=14*load-9*hit-18*follow;
    else p.turn=side*(11*load-7*hit-17*follow);
    return p;
}
struct Archery {
    Pose fingers;
    double pull=0,back=0,returning=0,vibration=0;
};
inline Archery bow(DzCombat::Phase phase,double time,double power,double recovery){
    Archery a;
    auto& p=a.fingers;
    p.stringHand=true;
    const bool draw=phase==DzCombat::Phase::Draw, release=phase==DzCombat::Phase::Recover;
    const double relax=release?DzMelee::smooth((time/recovery-.35)/.65):0.;
    const double hook=draw?DzMelee::smooth(time/.105):release?1.-DzMelee::smooth(time/.068):0.;
    p.hook=hook;
    p.open=release?DzMelee::smooth(time/.083)*(1.-relax):0.;
    a.pull=(draw || release)?34.*power*(1.-relax):0.;
    a.back=release?7.*DzMelee::smooth(time/.12)*(1.-relax)*power:0.;
    a.returning=release?1.-relax:0.;
    p.turn=-6.*hook*power+13.*p.open;
    if(release)a.vibration=power*(34.*(1.-DzMelee::smooth(time/.033))+2.6*std::sin(time*155.)*std::exp(-time*23.))*(1.-relax);
    return a;
}
}
