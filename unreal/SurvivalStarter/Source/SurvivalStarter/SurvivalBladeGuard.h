#pragma once
#include "SurvivalFinisher.h"

/** Sword defence uses camera-relative bearings and the height of frontal strikes. */
namespace DzBlade {
using DzFinish::Cut;
/** Front sectors share the shield's 120 degree coverage. Auto denotes an uncovered attack. */
inline Cut incoming(float forward,float right,bool high){
    if(forward<.5f)return Cut::Auto;
    if(std::abs(right)>.42f)return right>0?Cut::Right:Cut::Left;
    return high?Cut::Up:Cut::Down;
}
/** State persists across direction changes to prevent refreshing the parry by tapping arrows. */
struct Guard {
    bool held=false,armed=false;
    Cut side=Cut::Auto;
    float age=0,cooldown=0;
    /** A fresh press arms one timed parry. Holding the key only maintains a block. */
    void update(bool pressed,Cut selection,float dt){
        cooldown=std::max(0.f,cooldown-dt);
        if(pressed && !held){
            armed=cooldown<=0;
            if(armed)cooldown=.38f;
        }
        if(!pressed)armed=false;
        age=pressed?age+dt:0;
        held=pressed;side=pressed?selection:Cut::Auto;
    }
    /** Neutral guard softens frontal damage. A wrong side or exhausted guard offers no cover. */
    int defend(Cut attack,const DzCombat::Profile& p,float& energy){
        if(!held || attack==Cut::Auto)return p.Damage;
        const bool parry=armed && age<=.18f && side==attack;
        armed=false;
        if(side!=Cut::Auto && side!=attack)return p.Damage;
        const float cost=p.GuardCost+4.f;
        if(energy<cost)return p.Damage;
        energy-=cost;
        return parry?0:std::max(1,(p.Damage*3+9)/10);
    }
    /** Position the wrist relative to the idle sword grip. */
    DzCombat::CutPose pose()const{
        switch(side){
        case Cut::Left:return {9,-47,13,16,-32};
        case Cut::Right:return {11,5,15,12,32};
        case Cut::Up:return {10,-16,32,8,-78};
        case Cut::Down:return {12,-17,-8,-24,-72};
        default:return {12,-26,11,14,-45};
        }
    }
};
}
