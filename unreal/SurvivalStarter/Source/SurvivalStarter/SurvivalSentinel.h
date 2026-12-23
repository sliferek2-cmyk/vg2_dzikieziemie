#pragma once
#include "SurvivalNight.h"
#include "SurvivalBladeGuard.h"
#include "SurvivalPlayerFall.h"

/** Independent human defenders sharing the player's sector and timing rules. */
namespace DzSentinel {
using DzFinish::Cut;
enum class Reply {Open,Shield,Blade};
/** Convert a player's swing into the sector facing the opposing swordsman. */
inline Cut sector(Cut cut,float sign){
    if(cut==Cut::Down)return Cut::Up;
    if(cut==Cut::Up)return Cut::Down;
    return sign>0?Cut::Left:Cut::Right;
}
struct Fighter {
    int rank=-1,reads=0;
    float energy=60,age=0,hold=0,reaction=0,flash=0,recoil=0,step=0;
    Reply intent=Reply::Open,result=Reply::Open;
    Cut side=Cut::Auto;
    DzBlade::Guard blade;
    DzPlayerFall::Assault assault;
    /** Reserve a human combat profile without changing wild populations. */
    void equip(int slot,DzNight::Enemy& brain){
        *this=Fighter{};rank=slot;
        brain.select(1);brain.rhythm+=unsigned(slot)*14731u;
    }
    /** Drop guard when the shield breaks the stance or the fighter commits to attacking. */
    void cancel(){hold=0;intent=Reply::Open;blade.update(false,Cut::Auto,0);}
    /** Read a visible windup once. Role, fatigue and prior reads vary the response. */
    void watch(const DzNight::Enemy& b,Cut incoming,bool visible){
        cancel();
        if(rank<0 || !visible || b.Health<=0 || b.Telegraph || b.Stunned || recoil>0)return;
        const int choice=(rank+reads++)%4;
        if(choice==3 || energy<11)return;
        intent=(choice==0 || energy<15)?Reply::Shield:Reply::Blade;
        reaction=intent==Reply::Shield?.065f:((incoming==Cut::Right || rank==2)?.155f:.09f);
        side=incoming;age=0;hold=.39f;
    }
    /** Decay reactions and regenerate only out of guard. */
    void tick(float dt,const DzNight::Enemy& b,float speed){
        step+=speed*dt*.043f;
        flash=std::max(0.f,flash-dt);recoil=std::max(0.f,recoil-dt);
        if(b.Stunned || b.Telegraph || b.Health<=0)cancel();
        hold=std::max(0.f,hold-dt);age+=dt;
        if(hold<=0){intent=Reply::Open;energy=std::min(60.f,energy+dt*6);}
        blade.update(intent==Reply::Blade && age>=reaction,side,dt);
    }
    /** Recheck facing and commitment at contact. A parry stops only this victim's damage. */
    float receive(const DzNight::Enemy& b,float damage,float facing,Cut incoming){
        result=Reply::Open;flash=.42f;
        if(!b.Telegraph && !b.Stunned && facing>=.5f && hold>0 && age>=reaction){
            if(intent==Reply::Shield && energy>=11){energy-=11;result=Reply::Shield;damage=std::ceil(damage*.2f);}
            else if(intent==Reply::Blade && blade.defend(incoming,b.profile(),energy)==0){
                result=Reply::Blade;damage=0;
            }
        }
        recoil=result==Reply::Open?.26f:.11f;
        return damage;
    }
    /** Pose weight smoothly anticipates contact. */
    float lift()const{return std::clamp(std::min(age/.10f,hold/.11f),0.f,1.f);}
};
}
