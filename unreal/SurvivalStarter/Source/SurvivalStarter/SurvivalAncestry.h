#pragma once
#include "SurvivalAvatarModel.h"

namespace SurvivalAvatar {
    struct RacialTraits {
        float regen=1.f, damage=1.f, sprint=1.f, sneak=1.f;
        float healing=0.f, energy=0.f, duration=0.f;
        float pace=1.f, sprintCost=1.f;
    };
    // These are multipliers on the trained hero's values, never permanent upgrades.
    inline RacialTraits Traits(Ancestry kind,bool active=false){
        RacialTraits t;
        switch(kind){
            case Ancestry::Human:
                t.regen=1.15f;t.healing=25.f;break;
            case Ancestry::Orc:
                t.damage=.88f*(active?.5f:1.f);t.duration=8.f;break;
            case Ancestry::Elf:
                t.sprint=1.08f;t.pace=active?1.30f:1.f;t.duration=8.f;break;
            case Ancestry::Gnome:
                t.sneak=1.25f;t.energy=60.f;t.sprintCost=active?0.f:1.f;t.duration=8.f;break;
        }
        return t;
    }
    struct RacialPower {
        Ancestry kind=Ancestry::Human;
        double until=0.,ready=0.;
        void select(Ancestry next){
            if(kind!=next)until=0.;
            kind=next;
        }
        RacialTraits at(double now)const{return Traits(kind,now<until);}
        bool trigger(double now,float health){
            if(health<=0 || now<ready || (kind==Ancestry::Human && health>=100.f))return false;
            until=now+Traits(kind).duration;
            ready=now+45.;
            return true;
        }
    };
}
