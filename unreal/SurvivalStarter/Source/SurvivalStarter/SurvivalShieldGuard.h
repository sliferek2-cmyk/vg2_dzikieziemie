#pragma once
#include "SurvivalCombatModel.h"

namespace DzShield {
// Only an actual press arms a parry. Holding through a swing resumes a normal block.
struct Guard {
    bool held=false,pressed=false,armed=false;
    float age=0,cooldown=0,broken=0,recoil=0;
    void lower(){held=armed=false;age=0;}
    void update(bool button,bool ready,float dt){
        cooldown=std::max(0.f,cooldown-dt);
        broken=std::max(0.f,broken-dt);
        recoil=std::max(0.f,recoil-dt);
        const bool fresh=button && !pressed;
        pressed=button;
        if(!ready || !button || broken>0){lower();return;}
        if(!held){
            armed=fresh && cooldown<=0;
            if(armed)cooldown=.42f;
        }
        held=true;age+=dt;
        if(age>.23f)armed=false;
    }
    int defend(float facing,const DzCombat::Profile& p,float& stamina){
        if(!held || facing<.5f)return p.Damage;
        if(stamina<p.GuardCost){
            lower();broken=.65f;return p.Damage;
        }
        stamina-=p.GuardCost;
        const bool parry=armed;
        armed=false;recoil=.18f;
        return parry?0:p.Chip;
    }
};
}
