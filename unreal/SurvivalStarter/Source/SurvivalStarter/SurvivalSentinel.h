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
/** One decision per fall. Reserve a sword attack only after real travel. */
struct Recovery {
    DzPlayerFall::State motion;
    float cooldown=0,window=0;
    bool checked=false,counter=false;
    /** Preserve fatigue across repeated shield hits. */
    void reset(){motion={};checked=counter=false;window=0;}
    /** Vary reaction by role while leaving a chance to finish early. */
    bool due(int rank,float remaining)const{
        return rank>=0 && rank<3 && !checked && remaining<=1.68f-.08f*rank;
    }
    /** A wall or insufficient stamina keeps the normal prone animation. */
    bool start(bool clear,float& energy){
        if(checked)return false;
        checked=true;
        if(!clear || cooldown>0 || energy<20)return false;
        motion.begin();motion.escaped=true;cooldown=6;energy-=20;return true;
    }
    /** Integrate the same displacement curve as the player's roll. */
    float step(float dt){
        if(!motion.active)return 0;
        const float old=motion.retreat();
        motion.rollTime+=dt;
        return motion.retreat()-old;
    }
    /** Only an unobstructed recovery opens a short counter opportunity. */
    bool land(float travel){
        if(!motion.active || motion.rollTime<DzPlayerFall::RollDuration)return false;
        motion.active=false;
        if(travel>=DzPlayerFall::RollDistance-2)window=1.6f;
        return true;
    }
    /** Expire unused counters and release interrupted tells. */
    void tick(float dt,bool warning){
        cooldown=std::max(0.f,cooldown-dt);window=std::max(0.f,window-dt);
        if(!warning)counter=false;
    }
    /** Consume the window once at windup, never turning a counter into a bash. */
    void announce(DzPlayerFall::Assault& attack,float distance,float& energy){
        counter=window>0;window=0;
        if(counter)attack.shield=false;
        else attack.choose(distance,energy);
    }
};
struct Fighter {
    Recovery recovery;
    bool orc=false,ironBust=false;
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
        recovery.tick(dt,b.Telegraph);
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
