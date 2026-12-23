#pragma once
#include "SurvivalCombatModel.h"
#include <array>

/** One frontal cut per paid sword action. Coordinates are local centimetres, +Y to the right. */
namespace DzSword {
using namespace DzCombat;
constexpr int Capacity=3;
constexpr float HalfArc=1.134464014f; // 65 degrees
struct Target {float forward=0,right=0,height=0;bool visible=false;};
struct Contact {int slot;float angle;};
struct Contacts {Contact list[Capacity]{};int count=0;};
using Targets=std::array<Target,Capacity>;
/** Follow the existing wrist animation from the rightmost pose through centre and left. */
inline float angle(Phase mode,float time){
    const auto stats=Stats(Item::WoodenSword);
    if(mode==Phase::Windup && time<stats.Contact*.4f)return HalfArc;
    const auto cut=SwordArc(mode,time);
    if(mode==Phase::Windup)return HalfArc*std::clamp((cut.Side+30)/39.f,0.f,1.f);
    if(mode==Phase::Recover && time<stats.Recovery*.32f)
        return HalfArc*std::clamp((cut.Side+30)/23.f,-1.f,0.f);
    return -HalfArc;
}
/** Use centre distance, a vertical guard and an independent sight test for each victim. */
inline bool eligible(const Target& p){
    const float r=Stats(Item::WoodenSword).Reach;
    return p.visible && p.forward>0 && std::abs(p.height)<=110 &&
        p.forward*p.forward+p.right*p.right+p.height*p.height<=r*r;
}
/** Three deliberate sword presses, measured from each successful start. */
struct Chain {
    int stage=0;
    float window=0;
    /** Advance only after paying for an attack. */
    void start(){stage=window>0 && stage<3?stage+1:1;window=1.f;}
    /** Expire continuation without changing an ongoing pose. */
    void tick(float dt){window=std::max(0.f,window-dt);}
    /** Return slash mirrors the original arc. */
    float sign()const{return stage==2?-1.f:1.f;}
    /** The diagonal finisher rewards completing the full sequence. */
    float damage(float base)const{return stage==3?base*1.5f:base;}
    /** Mirror around the central wrist pose and raise the final backswing. */
    CutPose pose(Phase mode,float time)const{
        auto p=SwordArc(mode,time);
        const auto stats=Stats(Item::WoodenSword);
        float weight=mode==Phase::Windup?std::min(1.f,time/(stats.Contact*.4f)):
            mode==Phase::Recover?std::clamp((1.f-time/stats.Recovery)/.68f,0.f,1.f):0.f;
        if(stage==2){p.Side=-60.f*weight-p.Side;p.Roll=-p.Roll;}
        if(stage==3){p.Up+=angle(mode,time)*12.f*weight;p.Pitch-=weight*12.f;}
        return p;
    }
};
/** One shield impact with separate recovery, lockout and displacement. */
struct Bash {
    float time=0,cooldown=0,pushTime=0;
    bool active=false;
    /** Pay even if the enemy leaves range during startup. */
    bool begin(float& stamina){
        if(active || cooldown>0 || stamina<20)return false;
        stamina-=20;time=0;cooldown=1.6f;active=true;return true;
    }
    /** Emit exactly one impact, including on a long frame. */
    bool tick(float dt){
        cooldown=std::max(0.f,cooldown-dt);
        if(!active)return false;
        const float old=time;time+=dt;active=time<.46f;
        return old<.16f && time>=.16f;
    }
    /** Normalized extension of the shield arm. */
    float lift()const{return active?std::clamp(std::min(time/.16f,(.46f-time)/.30f),0.f,1.f):0.f;}
    /** Only the nearest visible body within 165 cm and 30 degrees can be pushed. */
    int pick(const Targets& targets)const{
        float best=165.f*165.f;int slot=-1;
        for(int i=0;i<Capacity;++i){
            const auto& p=targets[i];
            const float d=p.forward*p.forward+p.right*p.right+p.height*p.height;
            if(eligible(p) && std::abs(p.right)<=.5773503f*p.forward && d<=best){slot=i;best=d;}
        }
        return slot;
    }
    /** Integrate a decelerating knockback over 0.32 s, distance in centimetres. */
    float push(float dt){
        const float before=pushTime;
        pushTime=std::max(0.f,pushTime-dt);
        return 135.f*(before*before-pushTime*pushTime)/(.32f*.32f);
    }
};
struct Sweep {
    float sign=1;
    bool open=false;
    unsigned mask=0;
    float previous=HalfArc;
    /** Call only after Action::Begin has charged stamina. */
    void begin(float direction=1){sign=direction;open=true;mask=0;previous=HalfArc;}
    /** Collect intersections in chronological order, even when a frame spans several bodies. */
    Contacts step(const Action& action,const Targets& candidates){
        Contacts hits;
        if(!open)return hits;
        if(action.Equipped!=Item::WoodenSword || action.Mode==Phase::Idle || action.Mode==Phase::Draw){
            open=false;return hits;
        }
        const auto stats=Stats(Item::WoodenSword);
        if(action.Mode==Phase::Windup && action.Time<stats.Contact*.4f)return hits;
        const float next=angle(action.Mode,action.Time);
        for(int i=0;i<Capacity;i++){
            const auto& p=candidates[i];
            if((mask&(1u<<i)) || !eligible(p))continue;
            const float direction=std::atan2(sign*p.right,p.forward);
            if(direction>previous || direction<next)continue;
            int k=hits.count++;
            while(k>0 && hits.list[k-1].angle<direction){hits.list[k]=hits.list[k-1];--k;}
            hits.list[k]={i,direction};mask|=1u<<i;
        }
        for(int i=0;i<hits.count;++i)hits.list[i].angle*=sign;
        previous=next;
        if(action.Mode==Phase::Recover && action.Time>=stats.Recovery*.32f)open=false;
        return hits;
    }
};
}
