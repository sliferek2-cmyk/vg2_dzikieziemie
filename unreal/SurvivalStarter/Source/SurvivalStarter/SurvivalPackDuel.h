#pragma once
#include "SurvivalEcology.h"

/** Local player encounter, restricted to one den. Actors stay owned by the wildlife stream. */
namespace DzPack {
struct Candidate {
    float distance=0,aim=0;
    bool clear=false,ready=false,committed=false;
};
using View=std::array<Candidate,DzEco::Slots>;
struct Group {
    int ids[DzEco::Slots]={-1,-1,-1};
    int count=0,last=-1,active=-1;
    float pause=0,approach=0;
    float waiting[DzEco::Slots]{};
    /** Convert a population slot to its stable position in this pack. */
    int find(int id)const{
        for(int i=0;i<DzEco::Slots;i++)if(id>=0 && ids[i]==id)return i;
        return -1;
    }
    /** Reserve only living members of the same den. No duplicate simulation or transfers. */
    bool join(DzEco::World& w,int id){
        if(id<0 || id>=DzEco::Population || !w.ready(id) || w.animals[id].prey>=0)return false;
        int slot=id%DzEco::Slots;
        for(int other:ids)if(other>=0 && other/DzEco::Slots!=id/DzEco::Slots)return false;
        if(ids[slot]>=0 || !w.claim(id))return false;
        ids[slot]=id;++count;return true;
    }
    /** Release once, preserving health on escape and counting only the killed animal. */
    bool leave(DzEco::World& w,int id,bool killed){
        int slot=find(id);if(slot<0)return false;
        if(killed)w.die(id,{});else w.release(id);
        if(active==slot){last=slot;active=-1;approach=0;pause=.55f;}
        ids[slot]=-1;waiting[slot]=0;
        if(--count==0)*this=Group{};
        return true;
    }
    /** Prefer the enemy under the reticle, with a small bias for the current target. */
    int focus(const View& v,int previous)const{
        float best=-1e6f;int result=-1;
        for(int i=0;i<DzEco::Slots;i++)if(ids[i]>=0){
            float score=v[i].aim*4.f-std::min(v[i].distance,1800.f)*.0006f+
                (v[i].clear?10.f:0.f)+(ids[i]==previous?.04f:0.f);
            if(score>best){best=score;result=ids[i];}
        }
        return result;
    }
    /** Never preempt an announced combo, jump or guard manoeuvre. */
    int choose(const View& v,float dt){
        // Waiting time breaks equal-range ties and prevents two fast members starving a third.
        for(int i=0;i<DzEco::Slots;i++){
            if(ids[i]<0 || !v[i].clear || i==active)waiting[i]=0;
            else waiting[i]=std::min(12.f,waiting[i]+dt);
        }
        pause=std::max(0.f,pause-dt);
        if(active>=0 && ids[active]>=0){
            if(v[active].committed){approach=0;return active;}
            approach=std::max(0.f,approach-dt);
            if(approach>0 && v[active].ready && v[active].clear && v[active].distance<480)return active;
        }
        if(active>=0){last=active;active=-1;pause=.55f;}
        if(pause>0 && count>1)return -1;
        float best=1e6f;
        for(int i=0;i<DzEco::Slots;i++){
            if(ids[i]<0 || !v[i].ready || !v[i].clear || v[i].distance>390)continue;
            const float score=v[i].distance+(last==i?120.f:0.f)-waiting[i]*80.f;
            if(score<best){best=score;active=i;}
        }
        if(active>=0)approach=1.6f;
        return active;
    }
    /** Keep a bounded approach, but release immediately after a genuine strike or interruption. */
    void finish(bool committed,bool chasing){
        if(active<0)return;
        if(committed){approach=0;return;}
        if(chasing && approach>0)return;
        last=active;active=-1;pause=.55f;
    }
    /** Hold distinct flanks while the attacker closes, reserving room around the hero. */
    float wing(int slot)const{
        if(count<2 || slot==active)return 0;
        const int centre=active>=0?active:(last>=0?last:0);
        return (slot-centre+3)%3==1?1.f:-1.f;
    }
};
/** Quantize attacker bearing relative to the camera for an off-target warning. */
inline int bearing(float forward,float right){
    if(forward<-.6f)return 2;
    if(forward>.8f)return 0;
    return right>0?1:-1;
}
}
