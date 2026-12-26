#pragma once
#include "SurvivalCombatModel.h"
#include <cmath>

namespace DzMelee {
using DzCombat::Item;
using DzCombat::Phase;
enum class Style {Unarmed,Thrust,Chop,Hatchet,Smash,Flail,Slash,Staff,Knife};
inline Style style(Item w){
    switch(w){
    case Item::Fists:return Style::Unarmed;
    case Item::StoneAxe:return Style::Hatchet;
    case Item::PineAxe:case Item::FrostAxe:case Item::BattleAxe:return Style::Chop;
    case Item::SunLance:case Item::AzureFork:case Item::StoneSpear:case Item::RubyRapier:return Style::Thrust;
    case Item::StoneMace:case Item::WoodenClub:case Item::ThornMace:case Item::SteppeHammer:return Style::Smash;
    case Item::WarChain:return Style::Flail;
    case Item::WoodenStaff:return Style::Staff;
    case Item::StoneKnife:return Style::Knife;
    default:return Style::Slash;
    }
}
inline float multiplier(Item w,float distance){
    if(style(w)==Style::Thrust)return distance<125?.72f:distance>DzCombat::Stats(w).Reach*.70f?1.22f:1.f;
    if(style(w)==Style::Flail)return distance<128?.5f:distance>190?1.3f:1.f;
    return 1.f;
}
// Contact is sampled once, after the stamina reservation. Long weapons need room.
inline float damage(Item w,float distance,float aim,bool clear){
    const auto stats=DzCombat::Stats(w);
    if(!clear || stats.Reach<=0 || distance>stats.Reach || distance<0)return 0;
    float cone=.72f;
    switch(style(w)){
    case Style::Thrust:cone=.91f;break;
    case Style::Flail:cone=.58f;break;
    case Style::Unarmed:cone=.82f;break;
    case Style::Staff:cone=.60f;break;
    case Style::Chop:cone=.81f;break;
    case Style::Hatchet:cone=.75f;break;
    case Style::Smash:cone=.69f;break;
    case Style::Knife:cone=.87f;break;
    default:break;
    }
    return aim>cone?stats.Damage*multiplier(w,distance):0;
}
inline int stress(Item w){
    return style(w)==Style::Smash || style(w)==Style::Chop?2:1;
}
inline double smooth(double t){t=std::clamp(t,0.,1.);return t*t*(3.-2.*t);}
struct Motion {
    double load=0,hit=0,follow=0;
    double x=0,y=0,z=0,pitch=0,yaw=0;
};
// Shared timing for first-person grip and external arm IK. Wind up, connect, follow through.
inline Motion motion(Item w,Phase mode,double time,double sign=1){
    const auto stats=DzCombat::Stats(w);
    Motion p;
    if(stats.Reach<=0)return p;
    if(mode==Phase::Windup){
        const double t=time/stats.Contact;
        p.hit=smooth((t-.43)/.57);
        p.load=smooth(t/.43)*(1.-p.hit);
    }else if(mode==Phase::Recover){
        const double t=time/stats.Recovery;
        p.hit=1.-smooth(t/.33);
        p.follow=(1.-p.hit)*(1.-smooth((t-.33)/.67));
    }
    const double b=p.load,h=p.hit,f=p.follow;
    switch(style(w)){
    case Style::Unarmed:p.x=34*h-7*b+9*f;p.y=sign*(-9*h+5*b);p.z=6*h-3*f;break;
    case Style::Thrust:p.x=36*h-14*b+15*f;p.y=7*b-9*h;p.z=4*h;p.pitch=15*b-13*h-15*f;break;
    case Style::Chop:p.x=20*h-20*b+6*f;p.y=-11*h-22*f;p.z=33*b-7*h-26*f;p.pitch=77*b-47*h-88*f;break;
    case Style::Hatchet:p.x=23*h-7*b;p.y=12*b-12*h-26*f;p.z=17*b-14*f;p.pitch=30*b-51*h-72*f;p.yaw=23*b-26*f;break;
    case Style::Smash:p.x=18*h-12*b;p.y=24*b-14*h-33*f;p.z=19*b-19*f;p.pitch=38*b-49*h-77*f;p.yaw=48*b-44*f;break;
    case Style::Flail:p.x=17*h-8*b;p.y=28*b-17*h-36*f;p.z=16*b-6*f;p.pitch=19*b-27*h-45*f;p.yaw=75*b-73*f;break;
    case Style::Staff:p.x=17*h-12*b;p.y=22*b-18*h-34*f;p.z=7*b-6*f;p.yaw=58*b-48*f;break;
    case Style::Knife:p.x=29*h-6*b;p.y=4*b-9*h;p.pitch=-46*h;break;
    default:p.x=19*h-5*b;p.y=sign*(26*b-16*h-37*f);p.z=15*b-8*f;p.yaw=sign*(57*b-62*f);p.pitch=18*b-51*h-58*f;break;
    }
    return p;
}
}
