#pragma once
#include "SurvivalStride.h"

/** Procedural overlays in local rig units. The capsule supplies travel and gravity. */
namespace DzLocomotion {
using namespace DzSickle;
struct Pattern {float cycle,lift,swing,lean,flight,dodge;};
/** Select stride length and weight transfer for each skeleton. */
inline Pattern pattern(Species form){
    switch(form){
    case Species::Hound:return {125,22,.58f,-.21f,.41f,392};
    case Species::Warden:return {111,15,.31f,-.11f,.66f,215};
    case Species::Wraith:return {105,12,.24f,-.055f,.74f,305};
    default:return {76,16,0,0,.60f,355};
    }
}
/** Initiate only the first warning. The existing brain checks cover, arc and distance on contact. */
inline bool launch(DzNight::Enemy& b,float gap,bool clear){
    if(b.Id==Id)return pounce(b,gap,clear);
    if(!clear || b.Health<=0 || b.Telegraph || b.Combo || b.Delay>0 || b.Stunned)return false;
    if(gap<b.profile().Start+70 || gap>390)return false;
    b.Telegraph=true;b.Delay=b.profile().Warning;return true;
}
/** Advance stride by travelled distance, preserving the original velocity for banking. */
inline void advance(Stride& s,Species form,float dt,float speed,float lateral,float vertical,bool falling){
    const float prior=s.phase;
    s.tick(dt,speed,lateral,vertical,falling);
    s.phase=std::fmod(prior+dt*speed/pattern(form).cycle,1.f);
}
/** Alternate planted and lifted half cycles with a lateral component for evasion. */
inline V foot(const Stride& s,Pattern p,int side){
    const float t=std::fmod(s.phase+.5f*side,1.f);
    const float x=p.cycle*(t<.5f?.25f-t:.5f*Ease(2*t-1)-.25f);
    const float z=t<.5f?0:p.lift*std::sin((t-.5f)*6.283185f);
    return V{x*std::sqrt(std::max(0.f,1-s.side*s.side)),x*s.side,z}*(s.run*(1-s.air));
}
/** Preserve thigh, shin and hock lengths while targeting the moving support. */
inline void leg(M* a,const V* bind,int j,M torso,V shift){
    const V hip=Apply(a[j],bind[j]),k=Apply(a[j+1],bind[j+1]),ankle=Apply(a[j+2],bind[j+2]);
    V anchor=Apply(torso,hip),goal=ankle+shift;
    V knee=solve(anchor,goal,{1,0,0},length(k-hip),length(ankle-k));
    a[j]=DzFall::Compose(aim(k-hip,knee-anchor,hip,anchor),a[j]);
    a[j+1]=DzFall::Compose(aim(ankle-k,goal-knee,k,knee),a[j+1]);
    for(int i=j+2;i<=j+3;++i){
        V d=goal-ankle;a[i].M[3]+=d.X;a[i].M[7]+=d.Y;a[i].M[11]+=d.Z;
    }
}
/** Bank, absorb landing and recoil in local space, with counter-swing from each shoulder. */
template<class Probe> void upright(M* a,Species form,const Stride& s,bool attack,Probe floor){
    const auto p=pattern(form);
    const V* bind=Bind[int(form)-1];
    const int first=form==Species::Hound?9:7,count=form==Species::Wraith?43:49;
    V delta[2]{};
    float base=0;
    for(int side=0;side<2;side++){
        int j=first+18*side;
        V d=foot(s,p,side)*(attack?0.f:1.f);
        V tip=Apply(a[j+3],bind[j+3])+d;
        float z=std::clamp(float(floor({tip.X,tip.Y,0})),-38.f,38.f)*(1-s.air);
        base+=z*.5f;
        delta[side]=d+V{side?11.f:-12.f,0,side?27.f:14.f}*s.air+V{0,0,z};
    }
    const float recoil=std::sin(s.shock*3.141593f),wave=std::cos(s.phase*6.283185f);
    const float run=attack?0:s.run*(1-s.air);
    V pivot=Apply(a[1],bind[1]),shift=s.push*(recoil*9);
    shift.Z+=base-8*std::sin(s.land*3.141593f)-run*(4+4*wave*wave);
    M body=DzTarantula::Hinge(pivot,pivot+shift,1,0,p.lean*run+.21f*s.pitch+.24f*recoil);
    body=DzFall::Compose(body,DzTarantula::Hinge(pivot,pivot,0,1,-.19f*s.side*run-.23f*s.push.Y*recoil));
    for(int side=0;side<2;side++){
        const int j=first+18*side;
        leg(a,bind,j,body,delta[side]);
        V shoulder=Apply(a[j+5],bind[j+5]);
        M arm=DzTarantula::Hinge(shoulder,shoulder,1,0,(side?1:-1)*p.swing*wave*run+(attack?0:.45f*s.air));
        for(int i=j+5;i<j+18;i++)a[i]=DzFall::Compose(arm,a[i]);
    }
    for(int i=0;i<count;i++){
        if((i>=first && i<first+4)||(i>=first+18 && i<first+22))continue;
        a[i]=DzFall::Compose(body,a[i]);
    }
}
/** Apply exactly one rig overlay, retaining native attacks except for the paired sickles. */
template<class Probe> void animate(M* a,int id,const Stride& s,Drive drive,bool attack,Probe floor){
    const auto form=DzNight::rig(id);
    if(form!=Species::Spider){upright(a,form,s,attack,floor);return;}
    if(id==Id)pose(a,drive);
    else drive.weight=attack?1.f:0.f;
    stride(a,s,drive,floor);
}
}
