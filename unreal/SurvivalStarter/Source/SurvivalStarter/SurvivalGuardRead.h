#pragma once
#include "SurvivalNight.h"

/** Short-lived memory for a single player duel. Wildlife never inherits shield observations. */
namespace DzGuard {
enum class Phase { Ready, Feint, Circle, Settle };
struct Read {
    Phase phase=Phase::Ready;
    int blocks=0;
    float memory=0,cooldown=0,time=0,side=1,duration=0;
    /** Erase the opening after a hit, parry, interruption or lost target. */
    void cancel(){
        blocks=0;memory=0;time=0;phase=Phase::Ready;
    }
    /** Count only successful ordinary blocks. A perfect parry always earns full stun. */
    void observe(int loss,const DzCombat::Profile& p){
        if(loss<=0 || loss!=p.Chip){cancel();return;}
        blocks=std::min(2,blocks+1);memory=8.f;
    }
    /** A shallow lifted arm, never reaching the damaging part of the animation. */
    float lift()const{
        if(phase!=Phase::Feint)return 0;
        const float u=std::clamp(time/.48f,0.f,1.f);
        return std::sin(3.14159265f*u);
    }
    /** Use a bounded tangential speed that scales with reach and species. */
    float speed(float range)const{
        return phase==Phase::Circle?std::clamp(range*1.52f/duration,130.f,355.f):0.f;
    }
    /** Consume movement only while manoeuvring. Actual attacks still use the normal decision timer. */
    bool advance(DzNight::Enemy& b,float dt,float range,bool clear,bool grounded,bool guarding,float facing){
        memory=std::max(0.f,memory-dt);cooldown=std::max(0.f,cooldown-dt);
        if(memory<=0)blocks=0;
        const auto p=b.profile();
        if(b.Health<=0 || b.Stunned || !clear || !grounded || range>p.Start+55){
            cancel();return false;
        }
        if(b.Telegraph || b.Combo || b.Delay>dt)return false;
        if(phase==Phase::Ready){
            if(blocks<2 || cooldown>0 || !guarding || facing<.5f || range>p.Start)return false;
            side=b.leadLeft()?1.f:-1.f;
            duration=b.Form==DzCombat::Species::Warden?.98f:b.Form==DzCombat::Species::Hound?.66f:.82f;
            dt-=b.Delay;b.Delay=0;
            cooldown=6;blocks=0;phase=Phase::Feint;time=0;
        }
        time+=dt;
        if(phase==Phase::Feint && time>=.48f){time-=.48f;phase=Phase::Circle;}
        if(phase==Phase::Circle && time>=duration){time-=duration;phase=Phase::Settle;}
        if(phase==Phase::Settle && time>=.16f){cancel();return false;}
        return true;
    }
};
}
