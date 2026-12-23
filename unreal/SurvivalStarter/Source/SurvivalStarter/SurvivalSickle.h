#pragma once
#include "SurvivalRagdoll.h"
#include "SurvivalNight.h"

/** Original paired claw attack for roster slot 41. No external animation data. */
namespace DzSickle {
using namespace DzRag;
using DzTarantula::Ease;
constexpr int Id=40;
constexpr float First=.72f,Second=1.10f,End=1.57f;
struct Drive {
    float time=0,weight=0;
    bool winding=false,second=false;
    /** Follow the actual combat warning. A parry, stagger or miss cancels the follow-up. */
    void advance(const DzNight::Enemy& brain,float dt){
        if(brain.Id!=Id || brain.Health<=0){*this={};return;}
        if(brain.Telegraph){
            const float target=(brain.Combo?Second:First)-brain.Delay;
            if(!winding || second!=brain.Combo)time=target-dt;
            time=std::clamp(std::max(target,time+dt),0.f,brain.Combo?Second:First);
            weight=std::min(1.f,weight+dt/.13f);
            second=brain.Combo;winding=true;
        }else if(weight>0){
            if(winding && second && !brain.Stunned && time>Second-.15f)time=Second;
            winding=false;
            if(second && time>=Second && !brain.Stunned){
                time=std::min(End,time+dt);
                if(time>=End)weight=0;
            }else weight=std::max(0.f,weight-dt/.23f);
        }
    }
};
/** Zero-slope ease through a time interval. */
inline float ramp(float t,float a,float b){return Ease((t-a)/(b-a));}
/** Rotate a live bone between two limb directions while keeping its proximal attachment. */
inline M aim(V from,V to,V oldRoot,V newRoot){
    const V x=swing(from,to,{1,0,0}),y=swing(from,to,{0,1,0}),z=swing(from,to,{0,0,1});
    const V p=newRoot-swing(from,to,oldRoot);
    return {{x.X,y.X,z.X,p.X,x.Y,y.Y,z.Y,p.Y,x.Z,y.Z,z.Z,p.Z}};
}
/** Solve a two-link limb in its preferred plane and clamp extension before singularity. */
inline V solve(V hip,V& goal,V pole,float upper,float lower){
    V axis=unit(goal-hip);
    if(length(axis)<.9f)axis={1,0,0};
    float span=std::clamp(length(goal-hip),std::abs(upper-lower)+.1f,upper+lower-.3f);
    goal=hip+axis*span;
    V bend=unit(pole-axis*dot(pole,axis));
    if(length(bend)<.9f)bend=unit(cross(axis,std::abs(axis.Z)<.9f?V{0,0,1}:V{0,1,0}));
    const float d=(upper*upper-lower*lower+span*span)/(2*span);
    return hip+axis*d+bend*std::sqrt(std::max(0.f,upper*upper-d*d));
}
/** Lift outward, rake across the body and open the arm on the return. */
inline V target(V rest,float sign,float time){
    const bool right=sign>0;
    const float hit=right?First:Second;
    const float wind=ramp(time,right?0.f:.49f,hit-.22f);
    const float cut=ramp(time,hit-.22f,hit);
    const float back=ramp(time,hit+.016f,right?1.06f:End);
    V raised{56,sign*67,79};
    V reach{119,sign*1,44};
    const V arc=V{11,sign*10,12}*(4*cut*(1-cut));
    return rest+(raised-rest)*(wind*(1-back))+(reach-raised)*(cut*(1-back))+arc;
}
/** Recalculate all three transforms from the original joints. Supporting feet stay planted. */
inline void limb(M* palette,int row,bool right,float time,float weight,const M& body){
    auto l=DzTarantula::Left[row];
    float sign=right?1.f:-1.f;
    if(right){l.Hip.Y*=-1;l.Knee.Y*=-1;l.Ankle.Y*=-1;l.First+=15;}
    auto* a=palette+l.First;
    const V hip=Apply(a[0],l.Hip),knee=Apply(a[1],l.Knee),foot=Apply(a[2],l.Ankle);
    const V anchor=Apply(body,hip);
    V goal=foot;
    if(row==0)goal=foot+(target(foot,sign,time)-foot)*weight;
    V pole=knee-hip;
    if(row==0){
        const float reach=ramp(time,right?0.f:.49f,right?.5f:.88f)*(1-ramp(time,right?.74f:1.12f,right?1.06f:End))*weight;
        pole=pole*(1-reach)+V{-5,sign*8,43}*reach;
    }
    const V elbow=solve(anchor,goal,pole,length(knee-hip),length(foot-knee));
    const auto upper=aim(knee-hip,elbow-anchor,hip,anchor);
    const auto lower=aim(foot-knee,goal-elbow,knee,elbow);
    a[0]=DzFall::Compose(upper,a[0]);a[1]=DzFall::Compose(lower,a[1]);
    if(row==0){
        // Fold the tarsus below the blade during contact, keeping its tip behind the claw.
        V toe=Apply(a[2],{115.86f,sign*58.92f,1.04f})-foot;
        const float fold=ramp(time,right?.17f:.54f,right?.47f:.86f)*
            (1-ramp(time,right?.76f:1.13f,right?1.01f:End))*weight;
        V down=toe*(1-fold)+V{-13,sign*6,-31}*fold;
        const float limit=std::min(.9999f,(goal.Z-1.f)/length(toe));
        if(unit(down).Z< -limit){
            const auto horizontal=unit(V{down.X,down.Y,0});
            down=horizontal*std::sqrt(1-limit*limit)+V{0,0,-limit};
        }
        a[2]=DzFall::Compose(aim(toe,down,foot,goal),a[2]);
    }
    else{
        const V shift=goal-foot;
        a[2].M[3]+=shift.X;a[2].M[7]+=shift.Y;a[2].M[11]+=shift.Z;
    }
}
/** Lunge from the thorax in two impulses. Retain all six rear supports and both palps. */
inline void pose(M* palette,const Drive& drive){
    // Clear the floor with the two palp tips even in the original idle pose.
    for(int tip:{7,22}){
        V ankle=DzTarantula::Left[4].Ankle;
        if(tip==22)ankle.Y*=-1;
        V anchor=Apply(palette[tip],ankle);
        palette[tip]=DzFall::Compose(DzTarantula::Hinge(anchor,anchor,1,0,.39f),palette[tip]);
    }
    if(drive.weight<=0 || drive.time<=0 || drive.time>=End)return;
    const float t=drive.time,w=Ease(drive.weight);
    const float load=ramp(t,0,.47f)*(1-ramp(t,1.12f,End));
    const float thrust=ramp(t,.47f,First)*(1-ramp(t,First,.91f))+ramp(t,.88f,Second)*(1-ramp(t,Second,1.43f));
    const V root{0,0,26};
    const V shift=V{15*thrust-4*load,0,7*load-4*thrust}*w;
    const auto body=DzTarantula::Hinge(root,root+shift,1,0,(.19f*load-.15f*thrust)*w);
    for(int i=0;i<5;++i)palette[i]=DzFall::Compose(body,palette[i]);
    for(bool right:{false,true}){
        for(int row=0;row<4;++row)limb(palette,row,right,t,w,body);
        for(int j=5;j<8;++j){
            int index=j+(right?15:0);palette[index]=DzFall::Compose(body,palette[index]);
        }
    }
}
}
