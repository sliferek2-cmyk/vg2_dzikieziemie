#pragma once
#include <algorithm>
#include <cmath>

namespace DzMotion {
constexpr double Tau=6.283185307179586;
inline double ease(double u){
    u=std::clamp(u,0.,1.);
    return u*u*(3.-2.*u);
}
inline double approach(double from,double to,double dt,double response){
    return from+(to-from)*(-std::expm1(-dt*response));
}
struct Step {
    double offset,lift,pitch,arm;
    bool planted;
};
struct Motion {
    double phase=0,clock=0,weight=0,run=0,cycle=125,contact=.58;
    double forward=0,side=0,crouch=0,guard=0,battle=0,impact=0;
    void advance(double dt,double speed,double unit,double x,double y,bool low,bool fighting,double raised,double recoil){
        if(!std::isfinite(dt+speed+unit+x+y+raised+recoil) || dt<=0 || unit<=0)return;
        dt=std::min(dt,.1);
        clock=std::fmod(clock+dt,60.);
        const double v=std::max(0.,speed)/unit;
        const double target=ease((v-3.)/85.);
        const double blend=low?0.:ease((v-175.)/295.);
        const double prev=weight;
        weight=approach(weight,target,dt,target>weight?19.:14.);
        run=approach(run,blend,dt,10.);
        crouch=approach(crouch,low?1.:0.,dt,15.);
        battle=approach(battle,fighting?1.:0.,dt,10.);
        guard=approach(guard,raised,dt,23.);
        impact=approach(impact,recoil,dt,recoil>impact?39.:17.);
        if(v>3.){
            const double k=prev<.015?1.:-std::expm1(-dt*18.);
            forward+=(x-forward)*k;
            side+=(y-side)*k;
        }
        // Distance per complete stride. Shorter ground contact leaves a flight interval.
        const double span=std::clamp(77.+.4*v-14.*blend,84.,310.);
        cycle=approach(cycle,span,dt,16.);
        contact=std::clamp((74.-9.*run)/cycle,.205,.604);
        phase=std::fmod(phase+v*dt/cycle,1.);
    }
    Step foot(bool right)const{
        const double p=std::fmod(phase+(right?.5:0.),1.);
        const double half=.5*cycle*contact;
        const double arm=-std::cos(Tau*(p-.5*contact+.25));
        if(p<=contact)return {weight*(half-cycle*p),0.,0.,weight*arm,true};
        const double u=(p-contact)/(1.-contact);
        const double arch=16.*u*u*(1.-u)*(1.-u);
        // Hermite return matches the ground speed at release and touchdown.
        const double x=cycle*(ease(u)-u*(1.-contact)) - half;
        const double lift=(10.+24.*run)*(1.-.4*crouch)*arch*(1.+.62*run*(1.-2.*u));
        return {weight*x,weight*lift,weight*arch*((42.+32.*run)*u-28.-31.*run),weight*arm,false};
    }
    double sway()const{return -weight*(2.5-1.25*run)*std::cos(Tau*(phase-contact*.5));}
    double bounce()const{
        const double wave=std::cos(2.*Tau*(phase-contact*.5));
        return weight*(-5.5-2.8*run+(3.6-6.2*run)*wave);
    }
    double breath()const{return .72*std::sin(Tau*clock*.3)*(1.-weight);}
};
}
