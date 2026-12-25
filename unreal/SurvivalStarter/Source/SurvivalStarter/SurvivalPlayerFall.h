#pragma once
#include "SurvivalFinisher.h"

/** A shield tell precedes every attempt to knock the player down. */
namespace DzPlayerFall {
enum class Event { None, Rise, Miss, Lethal, Standing };
struct Assault {
    float cooldown=0,extension=0,execution=0;
    bool shield=false;
    /** Reserve a heavy attack on entering the tell, never at contact. */
    void choose(float distance,float& energy){
        shield=cooldown<=0 && distance<=150 && energy>=20;
        if(shield){cooldown=6;energy-=20;}
    }
    /** The arm extends into impact and retracts even on a miss. */
    void tick(float dt,bool warning,float remaining){
        cooldown=std::max(0.f,cooldown-dt);
        if(!warning)shield=false;
        extension=shield?std::clamp(1-remaining/.32f,0.f,1.f):std::max(0.f,extension-dt*5);
    }
    /** Resolve defence only after checking the actual distance and line of sight. */
    bool connects(float distance,bool clear,bool fullDamage)const{
        return shield && fullDamage && clear && distance<=150;
    }
};
constexpr float RollDuration=1.16f,RollDistance=144.f;
/** Local directions use the fallen fighter's facing, independent of the camera. */
enum class Route : int { Left=-1, Back=0, Right=1, Blocked=2 };
/** A clear retreat wins. Otherwise try both shoulders, testing each corridor once. */
template<class Probe> Route chooseRoute(bool preferRight,Probe clear){
    if(clear(Route::Back))return Route::Back;
    const Route first=preferRight?Route::Right:Route::Left;
    const Route other=preferRight?Route::Left:Route::Right;
    if(clear(first))return first;
    return clear(other)?other:Route::Blocked;
}
/** Last-resort defence. Only a confirmed frontal block unlocks a kick. */
struct Ground {
    float lift=0,age=-1,kick=-1;
    bool spent=false;
    /** Raise the shield only while all three escape paths are unavailable. */
    void prepare(float dt,bool trapped,bool shield,bool held,float energy){
        const bool ready=trapped && shield && held && energy>=12 && age<0;
        lift=std::clamp(lift+(ready || (age>=0 && age<.19f)?dt:-dt)*6.f,0.f,1.f);
        if(age>=0)age+=dt;
    }
    /** Pay once at the blade contact. Rear and side strikes bypass the shield. */
    bool block(bool lethal,bool trapped,float facing,float& energy){
        if(!lethal || !trapped || facing<.55f || lift<.95f || energy<12 || age>=0)return false;
        energy-=12;age=0;return true;
    }
    /** Start a paid kick, then recheck reach and cover on the contact frame. */
    bool advance(float dt,bool press,float& energy,float distance,float facing,bool clear){
        if(press && age>=0 && age<=.42f && kick<0 && energy>=10){
            kick=0;energy-=10;
        }
        if(kick<0)return false;
        kick+=dt;
        if(spent || kick<.14f)return false;
        spent=true;return clear && distance<=145 && facing>=.65f;
    }
    /** Normalized knee extension and retraction for the joint motors. */
    float extension()const{
        return std::clamp(std::min(kick/.14f,(.36f-kick)/.22f),0.f,1.f);
    }
};
struct State {
    float rollTime=0;
    /** Ease the capsule backwards along the original attack axis. */
    float retreat()const{
        float t=std::clamp(rollTime/.89f,0.f,1.f);
        return RollDistance*t*t*(3-2*t);
    }
    float age=0;
    bool active=false,escaped=false,resolved=false;
    /** Enter the physical phase once, regardless of concurrent challengers. */
    void begin(){if(!active)*this={0,0,true,false,false};}
    /** A brief recovery input lets the player evade the execution. */
    bool canRise()const{return active && !escaped && !resolved && age>=.60f && age<1.08f;}
    /** Drive the overhead sword pose through preparation, impact and follow-through. */
    float stroke()const{
        if(!active)return 0;
        if(age>1.52f)return std::max(0.f,1-(age-1.52f)*2.7f);
        return std::clamp((age-.72f)/.8f,0.f,1.f);
    }
    /** Resolve a single lethal strike against the actual displaced pelvis. */
    Event tick(float dt,bool recover,float& stamina,bool attackerReady,const DzSword::Target& target,Ground* guard=nullptr,float facing=0){
        if(!active)return Event::None;
        age+=dt;
        if(canRise() && recover && stamina>=20){
            stamina-=20;escaped=true;return Event::Rise;
        }
        if(escaped)rollTime+=dt;
        if(!resolved && age>=1.52f){
            resolved=true;
            DzFinish::Down down{2.4f-1.52f};
            if(attackerReady && down.finish(DzFinish::Cut::Down,target)){
                if(guard && !escaped && guard->block(true,true,facing,stamina))return Event::Miss;
                active=false;return Event::Lethal;
            }
            if(age<2.4f && (!escaped || rollTime<RollDuration))return Event::Miss;
        }
        if(escaped?rollTime>=RollDuration:age>=2.4f){active=false;return Event::Standing;}
        return Event::None;
    }
};
}
