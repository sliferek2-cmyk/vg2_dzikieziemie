#pragma once
#include "SurvivalMelee.h"

namespace DzNock {
constexpr float Seat=.66f,Ready=.82f;
struct Motion {
    double reach,lift,carry,turn,grasp,pull,rest;
};
inline Motion sample(DzCombat::Phase phase,double t,double power,double recovery){
    const bool draw=phase==DzCombat::Phase::Draw;
    const bool fired=phase==DzCombat::Phase::Recover;
    const auto ramp=[&](double start,double end){return DzMelee::smooth((t-start)/(end-start));};
    const double rest=fired?ramp(.33*recovery,recovery):draw?0.:1.;
    return {draw?ramp(0,.205):0.,draw?ramp(.215,.43):0.,draw?ramp(.43,Seat):0.,
        draw?ramp(.405,.585):0.,draw?ramp(.152,.216):0.,
        draw?power*ramp(Seat,Ready):fired?power:0.,rest};
}
// Latch a short valid release without granting extra charge during the
// remaining hand animation. Action still owns stamina, cancellation and fire.
inline DzCombat::Event advance(DzCombat::Action& action,float& queued,float dt,DzCombat::Item weapon,bool held,bool ammo,float& energy){
    using namespace DzCombat;
    if(action.Mode!=Phase::Draw || weapon!=action.Equipped || !SurvivalInventory::IsBow(weapon)){
        queued=-1;
        return action.Step(dt,weapon,held,ammo,energy);
    }
    const float elapsed=action.Time+dt;
    if(!ammo || energy<Stats(weapon).Cost){
        queued=-1;action.Mode=Phase::Idle;
        return Event::None;
    }
    if(!held && queued<0 && elapsed>=.15f && elapsed<Ready)queued=elapsed/1.1f;
    if(queued<0)return action.Step(dt,weapon,held,ammo,energy);
    const auto result=action.Step(dt,weapon,elapsed<Ready,ammo,energy);
    action.Power=queued;
    if(action.Mode!=Phase::Draw)queued=-1;
    return result;
}
}
