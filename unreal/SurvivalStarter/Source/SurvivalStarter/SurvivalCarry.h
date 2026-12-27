#pragma once
#include "SurvivalMelee.h"

namespace DzCarry {
using SurvivalInventory::Item;
inline int blade(Item weapon){
    const int grade=SurvivalInventory::Grade(weapon);
    if(weapon==Item::WoodenSword)return 0;
    if(!SurvivalInventory::LocalWeapon(weapon))return -1;
    return grade==0?1:grade==5?2:grade==9?3:-1;
}
struct Lengths {double throat,tip,width;};
constexpr Lengths sizing[]={{11,65,5.6},{16,56,7.5},{16,85,4.6},{25,92,12.6}};
struct State {
    double time=0,linger=0;
    void tick(double dt,bool equipped,bool engaged,bool urgent){
        if(!equipped){time=linger=0;return;}
        if(engaged || urgent)linger=.18;
        else linger=std::max(0.,linger-dt);
        // Reverse from the current point if another opponent joins.
        time=std::clamp(time+dt*(urgent?14.:linger>0?1.:-.86),0.,1.34);
    }
    double at(double a,double b)const{return DzMelee::smooth((time-a)/(b-a));}
    double reach()const{return at(0,.24);}
    double grip()const{return at(.16,.27);}
    double slide()const{return at(.27,.71);}
    double turn()const{return at(.71,1.10);}
    double shieldReach()const{return at(.28,.71);}
    double shieldGrip()const{return at(.60,.74);}
    double shieldLift()const{return at(.74,1.34);}
};
}
