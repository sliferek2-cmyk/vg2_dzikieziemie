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
struct Sweep {
    bool open=false;
    unsigned mask=0;
    float previous=HalfArc;
    /** Call only after Action::Begin has charged stamina. */
    void begin(){open=true;mask=0;previous=HalfArc;}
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
            const float direction=std::atan2(p.right,p.forward);
            if(direction>previous || direction<next)continue;
            int k=hits.count++;
            while(k>0 && hits.list[k-1].angle<direction){hits.list[k]=hits.list[k-1];--k;}
            hits.list[k]={i,direction};mask|=1u<<i;
        }
        previous=next;
        if(action.Mode==Phase::Recover && action.Time>=stats.Recovery*.32f)open=false;
        return hits;
    }
};
}
