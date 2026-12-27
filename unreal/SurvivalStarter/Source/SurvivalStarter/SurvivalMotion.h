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
    double pace=0,drive=0,settle=0;
    void advance(double dt,double speed,double unit,double x,double y,bool low,bool fighting,double raised,double recoil){
        if(!std::isfinite(dt+speed+unit+x+y+raised+recoil) || dt<=0 || unit<=0)return;
        dt=std::min(dt,.1);
        clock=std::fmod(clock+dt,60.);
        const double v=std::max(0.,speed)/unit;
        // Velocity lag gives the body time to lean into starts and sit back on stops.
        const double along=v*x;
        pace=approach(pace,along,dt,6.);
        drive=approach(drive,std::clamp((along-pace)/210.,-1.,1.),dt,14.);
        settle=approach(settle,impact,dt,9.);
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
        contact=std::clamp((68.-15.*run)/cycle,.5-.33*run,.604);
        phase=std::fmod(phase+v*dt/cycle,1.);
    }
    Step foot(bool right)const{
        const double p=std::fmod(phase+(right?.5:0.),1.);
        const double half=.5*cycle*contact;
        const double arm=-std::cos(Tau*(p-.5*contact+.25));
        const double heel=11.-8.*run, toe=19.+12.*run;
        if(p<=contact){
            const double t=p/contact;
            const double roll=heel*(1.-ease(t/.23))-toe*ease((t-.68)/.32);
            return {weight*(half-cycle*p),0.,weight*roll,weight*arm,true};
        }
        const double u=(p-contact)/(1.-contact);
        const double arch=16.*u*u*(1.-u)*(1.-u);
        // Hermite return matches the ground speed at release and touchdown.
        // Keep ground velocity at both ends. Tuck the shin under the thigh
        // during recovery, then bring the sole back under the body to land.
        const double tangent=cycle*(1.-contact)*u*(1.-u)*(1.-2.*u);
        const double retract=run*.85*ease((u-.44)/.28)*ease((1.-u)/.22);
        const double x=half*(2.*ease(u)-1.)-tangent*(1.-retract)-6.*run*arch;
        const double lift=(10.+24.*run)*(1.-.4*crouch)*arch*(1.+.62*run*(1.-2.*u));
        return {weight*x,weight*lift,weight*(-toe+(toe+heel)*ease((u-.24)/.7)-arch*(9.+15.*run)*(1.-u)),weight*arm,false};
    }
    // The rear heel follows a strike while the ball of the foot stays planted.
    double pivot(double hit,double follow)const{
        return battle*(1.-weight)*(1.-guard)*(1.-crouch)*std::clamp(.8*hit+follow,0.,1.);
    }
    double ready()const{
        return battle*(1.-weight)*(1.-guard)*std::sin(Tau*clock*.6);
    }
    double sway()const{return -weight*(2.5-1.25*run)*std::cos(Tau*(phase-contact*.5));}
    double bounce()const{
        const double wave=std::cos(2.*Tau*(phase-contact*.5));
        return weight*(-5.5-2.8*run+(3.6-6.2*run)*wave);
    }
    double breath()const{return .72*std::sin(Tau*clock*.3)*(1.-weight);}
};
}
