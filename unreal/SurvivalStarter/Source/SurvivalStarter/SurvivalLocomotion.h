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
    if(b.Id==Id){
        if(!pounce(b,gap,clear))return false;
        b.chooseLead();return true;
    }
    if(!clear || b.Health<=0 || b.Telegraph || b.Combo || b.Delay>0 || b.Stunned)return false;
    if(gap<b.profile().Start+70 || gap>390)return false;
    b.chooseLead();b.Telegraph=true;b.Delay=b.profile().Warning;return true;
}
/** Advance stride by travelled distance, preserving the original velocity for banking. */
inline void advance(Stride& s,Species form,float dt,float speed,float lateral,float vertical,bool falling){
    const float prior=s.phase;
    s.tick(dt,speed,lateral,vertical,falling);
    const auto p=pattern(form);
    const float fast=Ease((speed-p.cycle)/(form==Species::Warden?95.f:185.f));
    s.pace+=(fast-s.pace)*(1-std::exp(-dt*11.f));
    s.stretch=1+s.pace*(form==Species::Hound?.55f:form==Species::Spider?.39f:.33f);
    s.plant=.58f-.24f*s.pace;
    s.phase=std::fmod(prior+dt*speed/(p.cycle*s.stretch),1.f);
}
/** Alternate planted and lifted half cycles with a lateral component for evasion. */
inline V foot(const Stride& s,Pattern p,int side){
    return track(s,s.phase+.5f*side,p.cycle*s.stretch,p.lift*(.63f+.54f*s.pace),s.plant);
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
template<class Probe> void upright(M* a,Species form,const Stride& s,bool attack,Probe floor,float phase=0,float lead=1){
    const auto p=pattern(form);
    const V* bind=Bind[int(form)-1];
    const int first=form==Species::Hound?9:7,count=form==Species::Wraith?43:49;
    const float weight=attack?Ease(phase/.20f)*(1-Ease((phase-.69f)/.31f)):0;
    const float thrust=Ease((phase-.28f)/.29f)*(1-Ease((phase-.57f)/.43f));
    const float coil=weight*(1-Ease((phase-.28f)/.29f));
    const float effort=form==Species::Warden?1.15f:form==Species::Wraith?.65f:1.f;
    V delta[2]{};
    float base=0;
    for(int side=0;side<2;side++){
        int j=first+18*side;
        V d=foot(s,p,side)*((1-weight)*(side==s.limp?.48f:1.f));
        V tip=Apply(a[j+3],bind[j+3])+d;
        float z=std::clamp(float(floor({tip.X,tip.Y,0})),-38.f,38.f)*(1-s.air);
        base+=z*.5f;
        delta[side]=d+V{side?11.f:-12.f,0,side?27.f:14.f}*s.air+V{0,0,z};
    }
    const float recoil=std::sin(s.shock*3.141593f),wave=std::cos(s.phase*6.283185f);
    const float run=(1-weight)*s.run*(1-s.air);
    const float loadSide=std::cos((s.phase-.5f*s.plant)*6.283185f);
    V pivot=Apply(a[1],bind[1]),shift=s.push*(recoil*9);
    shift.X+=effort*(10*thrust-6*coil);
    shift.Y+=lead*(4*coil-5*thrust)-run*loadSide*(4-2*s.pace);
    shift.Z+=base-8*std::sin(s.land*3.141593f)-effort*(5*coil+3*thrust)
        -run*(5+2*s.pace+(5*s.pace-2.6f)*(2*loadSide*loadSide-1));
    if(s.limp>=0){
        const float side=s.limp==0?-1.f:1.f;
        const float load=run*(.5f-.5f*side*std::sin(s.phase*6.283185f));
        shift.Z-=8*load;
        shift.Y-=side*5*load;
    }
    M body=DzTarantula::Hinge(pivot,pivot+shift,1,0,p.lean*run*(.5f+.65f*s.pace)+.10f*coil-.14f*thrust+.21f*s.pitch+.24f*recoil);
    body=DzFall::Compose(body,DzTarantula::Hinge(pivot,pivot,0,1,-.19f*s.side*run-.23f*s.push.Y*recoil));
    const float yaw=lead*(.22f*coil-.27f*thrust)+.115f*wave*run;
    const float c=std::cos(yaw),sn=std::sin(yaw);
    M twist{{c,-sn,0,pivot.X*(1-c)+sn*pivot.Y,sn,c,0,pivot.Y*(1-c)-sn*pivot.X,0,0,1,0}};
    body=DzFall::Compose(body,twist);
    for(int side=0;side<2;side++){
        const int j=first+18*side;
        leg(a,bind,j,body,delta[side]);
        V shoulder=Apply(a[j+5],bind[j+5]);
        M arm=DzTarantula::Hinge(shoulder,shoulder,1,0,(side?1:-1)*p.swing*wave*run*(.63f+.58f*s.pace)+(attack?0:.45f*s.air));
        for(int i=j+5;i<j+18;i++)a[i]=DzFall::Compose(arm,a[i]);
    }
    for(int i=0;i<count;i++){
        if((i>=first && i<first+4)||(i>=first+18 && i<first+22))continue;
        a[i]=DzFall::Compose(body,a[i]);
    }
}
/** Apply exactly one rig overlay, retaining native attacks except for the paired sickles. */
template<class Probe> void animate(M* a,int id,const Stride& s,Drive drive,bool attack,Probe floor,float phase=0,float lead=1){
    const auto form=DzNight::rig(id);
    if(form!=Species::Spider){upright(a,form,s,attack,floor,phase,lead);return;}
    if(id==Id)pose(a,drive);
    else drive.weight=attack?Ease(phase/.22f)*(1-Ease((phase-.82f)/.18f)):0.f;
    stride(a,s,drive,floor);
}
/** Mirror a skin transform around the sagittal plane, including its translation. */
inline M reflect(M m){
    for(int k:{1,4,6,7,9})m.M[k]=-m.M[k];
    return m;
}
/** Reuse the paired sickle trajectory in either order without exchanging mesh attachments. */
inline void swapClaws(M* a){
    for(int j=8;j<=10;j++){
        M original=a[j];a[j]=reflect(a[j+15]);a[j+15]=reflect(original);
    }
}
/** Aim an upper arm and forearm along a high or low arc with the other arm guarding. */
inline void armStrike(M* a,const V* bind,int j,float side,bool active,bool high,float t,float w){
    const V root=Apply(a[j],bind[j]),elbow=Apply(a[j+1],bind[j+1]),hand=Apply(a[j+2],bind[j+2]);
    const float upper=length(elbow-root),lower=length(hand-elbow);
    const V wind{4,side*39,high?42.f:-26.f};
    const V reach{upper+lower,side*(-28.f),high?-12.f:-35.f};
    const V offset=active?wind+(reach-wind)*t:V{15,side*12,-46};
    const float arc=4*t*(1-t);
    V goal=hand+(root+offset-hand)*w;
    if(active)goal=goal+V{6,side*14,high?11.f:-6.f}*(w*arc);
    V bent=solve(root,goal,(elbow-root)*(1-w)+V{-15,side*27,-20}*w,upper,lower);
    M top=aim(elbow-root,bent-root,root,root);
    M bottom=aim(hand-elbow,goal-bent,elbow, bent);
    a[j]=DzFall::Compose(top,a[j]);
    for(int k=j+1;k<j+13;k++)a[k]=DzFall::Compose(bottom,a[k]);
}
/** Overlay a committed strike after locomotion, before the death pose is captured. */
inline void strike(M* a,const DzNight::Enemy& b,float phase,const Drive& drive){
    if(b.Id==Id){
        if(b.left && drive.weight>0)swapClaws(a);
        return;
    }
    if(phase<=0 || phase>=1)return;
    const bool spider=b.Form==Species::Spider;
    const float hit=spider?.79f:.57f;
    float t=ramp(phase,hit*.42f,hit);
    float w=ramp(phase,0,hit*.36f)*(1-ramp(phase,hit,1));
    if(spider){
        for(int j:{8,23}){
            const auto leg=DzTarantula::Left[0];
            V pivot=leg.Hip;if(j==23)pivot.Y*=-1;
            pivot=Apply(a[j],pivot);
            float angle=(b.leadLeft()==(j==8)?(.33f-.53f*t):-.31f)*w;
            M turn=DzTarantula::Hinge(pivot,pivot,1,0,angle);
            for(int i=j;i<j+3;i++)a[i]=DzFall::Compose(turn,a[i]);
        }
        return;
    }
    int start=b.Form==Species::Hound?14:12;
    const V* bind=Bind[int(b.Form)-1];
    armStrike(a,bind,start,-1,b.leadLeft(),b.high,t,w);
    armStrike(a,bind,start+18,1,!b.leadLeft(),b.high,t,w);
}
}
