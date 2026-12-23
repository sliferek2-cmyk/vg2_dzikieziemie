#pragma once
#include <algorithm>

/** Grounded evasion shared by the player controller and portable encounters. */
namespace DzEvade {
struct Motion {
    bool roll=false;
    float elapsed=0,remaining=0,cooldown=0;
    /** Reserve stamina once. Both actions share a short vulnerable recovery. */
    bool begin(bool rolling,float& energy){
        const float cost=rolling?25.f:14.f;
        if(cooldown>0 || remaining>0 || energy<cost)return false;
        energy-=cost;roll=rolling;elapsed=0;
        remaining=roll?.64f:.34f;cooldown=remaining+.22f;
        return true;
    }
    /** Normalized pose time independent of the frame rate. */
    float phase()const{return std::min(1.f,elapsed/(roll?.64f:.34f));}
    /** Only direct melee contact is avoided, after startup and before landing. */
    bool avoids()const{
        return remaining>0 && elapsed>=(roll?.10f:.04f) && elapsed<(roll?.40f:.20f);
    }
    /** Integrate a smoothstep displacement exactly, even across a long final frame. */
    float advance(float dt){
        if(dt<=0)return 0;
        cooldown=std::max(0.f,cooldown-dt);
        if(remaining<=0)return 0;
        const float a=phase();
        elapsed+=dt;remaining=std::max(0.f,remaining-dt);
        const float b=phase();
        return (roll?190.f:95.f)*(b*b*(3-2*b)-a*a*(3-2*a));
    }
};
}
