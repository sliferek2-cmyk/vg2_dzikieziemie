#pragma once
#include "SurvivalSickle.h"

namespace DzSickle {
/** Inputs in unscaled local centimetres. The character capsule owns all ballistic travel. */
struct Stride {
    float phase=0,run=0,side=0,air=0,pitch=0,land=0,shock=0;
    float pace=0,stretch=1,plant=.57f;
    V push{};
    int limp=-1;
    /** Latch the local direction before the opponent can rotate. */
    void hit(V direction){push=unit(direction);shock=1;}
    /** One cycle moves 76 cm. Fade recovery independently of the rendering rate. */
    void tick(float dt,float speed,float lateral,float vertical,bool falling){
        phase=std::fmod(phase+dt*speed/76.f,1.f);
        side=std::clamp(lateral/std::max(1.f,speed),-1.f,1.f);
        const float target=Ease(speed/78.f);
        run+=(target-run)*(1-std::exp(-dt*(target>run?23.f:14.f)));
        shock=std::max(0.f,shock-dt*2.35f);
        land=std::max(0.f,land-dt*4);
        if(!falling && air>.98f)land=1;
        air=std::clamp(air+(falling?9:-12)*dt,0.f,1.f);
        pitch=std::clamp(vertical/300.f,-1.f,1.f)*air;
    }
};
/** Lock a leaping warning to the normal hit validation and parry window. */
inline bool pounce(DzNight::Enemy& b,float gap,bool clear){
    if(b.Id!=Id || !clear || b.Health<=0 || b.Telegraph || b.Delay>0 || b.Stunned || gap<245 || gap>390)return false;
    b.Telegraph=true;b.Combo=false;b.Delay=First;return true;
}
/** Contact moves backwards at ground speed. The return matches both endpoint velocities. */
inline V track(const Stride& s,float phase,float distance,float height,float contact){
    const float t=std::fmod(phase,1.f);
    float x=distance*(.5f*contact-t),z=0;
    if(t>contact){
        const float u=(t-contact)/(1-contact);
        const float arch=16*u*u*(1-u)*(1-u);
        x+=distance*Ease(u);
        z=height*arch*(1+.38f*s.pace*(1-2*u));
    }
    return V{x*std::sqrt(std::max(0.f,1-s.side*s.side)),x*s.side,z}*(s.run*(1-s.air));
}
/** Alternate opposing supports with a short wave from front to back. */
inline V step(const Stride& s,int row,bool right){
    const float t=s.phase+((row+int(right))%2)*.5f+row*(.031f-.016f*s.pace);
    return track(s,t,76*s.stretch,14+5*s.pace,.62f-.10f*s.pace);
}
/** Move the torso with the grade and solve each supporting chain against a sampled floor. */
template<class Probe> void stride(M* bones,const Stride& s,const Drive& drive,Probe floor){
    float z[8]{},grade=0,bank=0,mean=0;
    V delta[8]{};
    for(int i=0;i<8;i++){
        int row=i%4;bool right=i>=4;
        auto l=DzTarantula::Left[row];
        V tip=l.Ankle+(l.Ankle-l.Knee)*.6f;
        tip.Z=0;if(right)tip.Y*=-1;
        delta[i]=step(s,row,right)*(1-drive.weight)*(s.limp==int(right)?.55f:1.f);
        z[i]=std::clamp(float(floor(tip+delta[i])),-68.f,68.f)*(1-s.air);
        grade+=z[i]*(row==0?1:row==3?-1:0)/400;
        bank+=z[i]*(right?1:-1)/640;mean+=z[i]/8;
    }
    const float impact=std::sin(s.shock*3.141593f),bounce=std::sin(s.land*3.141593f);
    V root{0,0,26},offset=s.push*(impact*13);
    const float travel=s.run*(1-s.air)*(1-drive.weight);
    offset.Z+=mean-6*bounce+(1.4f+1.6f*s.pace)*travel*std::cos(s.phase*12.56637f);
    offset.Y+=2.8f*travel*std::sin(s.phase*6.283185f);
    if(s.limp>=0)offset.Z-=5*s.run*(1-s.air)*(.5f+.5f*std::sin(s.phase*6.283185f));
    M body=DzTarantula::Hinge(root,root+offset,1,0,std::atan(grade)+.29f*s.pitch+.19f*impact);
    body=DzFall::Compose(body,DzTarantula::Hinge(root,root,0,1,std::atan(bank)-.20f*s.side*s.run-.27f*s.push.Y*impact));
    for(int i=0;i<35;i++){
        if(i<8 || (i>=20 && i<23))bones[i]=DzFall::Compose(body,bones[i]);
    }
    for(int i=0;i<8;i++){
        int row=i%4;
        auto l=DzTarantula::Left[row];
        if(i>=4){l.First+=15;l.Hip.Y*=-1;l.Knee.Y*=-1;l.Ankle.Y*=-1;}
        M* a=bones+l.First;
        V h=Apply(a[0],l.Hip),k=Apply(a[1],l.Knee),f=Apply(a[2],l.Ankle),anchor=Apply(body,h);
        V grounded=f+delta[i]+V{0,0,z[i]};
        V folded=Apply(body,f)+V{row<2?9.f:15.f,i<4?18.f:-18.f,17};
        V goal=grounded+(folded-grounded)*s.air;
        if(!row)goal=goal+(Apply(body,f)-goal)*Ease(drive.weight);
        V elbow=solve(anchor,goal,k-h,length(k-h),length(f-k));
        a[0]=DzFall::Compose(aim(k-h,elbow-anchor,h,anchor),a[0]);
        a[1]=DzFall::Compose(aim(f-k,goal-elbow,k,elbow),a[1]);
        V shift=goal-f;
        a[2].M[3]+=shift.X;a[2].M[7]+=shift.Y;a[2].M[11]+=shift.Z;
    }
}
}
