#pragma once
#include "SurvivalSwordSweep.h"

/** Optional directional inputs supplement the automatic three-hit chain. */
namespace DzFinish {
enum class Cut {Auto,Left,Right,Down,Up};
/** Resolve a single direction at the start of the swing. */
inline Cut select(bool left,bool right,bool down,bool up){
    if(down!=up)return down?Cut::Down:Cut::Up;
    if(left!=right)return left?Cut::Left:Cut::Right;
    return Cut::Auto;
}
/** Only vertical cuts use the narrow, single-victim contact test. */
inline bool vertical(Cut c){return c==Cut::Down || c==Cut::Up;}
/** Positive sign sweeps from the player's right toward the left. */
inline float direction(Cut c,const DzSword::Chain& chain){
    return c==Cut::Right?-1.f:c==Cut::Left?1.f:chain.sign();
}
/** Positive elevation raises the point, negative elevation brings it down. */
inline float elevation(Cut c,DzCombat::Phase phase,float time){
    return (c==Cut::Up?-1.f:1.f)*DzSword::angle(phase,time)/DzSword::HalfArc;
}
/** Keep the hand near the reticle during a vertical cut and return smoothly to rest. */
inline DzCombat::CutPose pose(Cut c,const DzSword::Chain& chain,DzCombat::Phase phase,float time){
    if(c==Cut::Auto)return chain.pose(phase,time);
    if(!vertical(c)){
        DzSword::Chain side;side.stage=c==Cut::Right?2:1;
        return side.pose(phase,time);
    }
    const auto stats=DzCombat::Stats(DzCombat::Item::WoodenSword);
    float w=phase==DzCombat::Phase::Windup?time/(stats.Contact*.4f):
        phase==DzCombat::Phase::Recover?(1-time/stats.Recovery)/.68f:0;
    w=std::clamp(w,0.f,1.f);
    float e=elevation(c,phase,time);
    return {14*w,-30*w,(5+26*e)*w,(-15+58*e)*w,-6*w};
}
/** A close, downward strike can finish one prone enemy. Standing targets still block it. */
inline int nearest(const DzSword::Targets& targets){
    int slot=-1;float best=216*216;
    for(int i=0;i<DzSword::Capacity;i++){
        const auto& p=targets[i];
        float d=p.forward*p.forward+p.right*p.right+p.height*p.height;
        if(DzSword::eligible(p) && std::abs(p.right)<=.325f*p.forward && d<best){best=d;slot=i;}
    }
    return slot;
}
/** A living victim falls, lies exposed, then blends back into locomotion. */
struct Down {
    float remaining=0;
    /** Require a close deliberate bash and prevent repeated stun refresh. */
    bool begin(bool heavy,float distance){
        if(!heavy || distance>150 || remaining>0)return false;
        remaining=2.4f;return true;
    }
    /** Advance independently of target selection. */
    void tick(float dt){remaining=std::max(0.f,remaining-dt);}
    /** End the opportunity as soon as the creature starts getting up. */
    bool exposed()const{return remaining<=1.8f && remaining>.48f;}
    /** Blend factor for recovery. */
    float weight()const{return std::min(1.f,remaining/.48f);}
    /** Damage still goes through the creature's normal death and resurrection rules. */
    bool finish(Cut c,const DzSword::Target& p)const{
        return c==Cut::Down && exposed() && DzSword::eligible(p) &&
            std::abs(p.right)<=.325f*p.forward &&
            p.forward*p.forward+p.right*p.right+p.height*p.height<=180*180;
    }
};
}
