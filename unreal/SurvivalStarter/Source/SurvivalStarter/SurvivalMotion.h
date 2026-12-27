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
    Step last[2]{},resume[2]{};
    double restart=1.;
    double stopTime=1.,stopWeight=0.,hand=0.,shoulder=0.,shield=0.;
    bool supportRight=false;
    double air=0,tuck=0,fallSpeed=0,landing=0,landTime=1,lead=1;
    bool airborne=false;
    // 12 kg is the heaviest complete suit. Smooth equipment swaps in real time.
    double burden=0.,legLoad=0.,armLoad=0.;
    void armour(double dt,int total,int legs,int arms){
        if(!std::isfinite(dt) || dt<=0)return;
        auto follow=[&](double value,double target){
            return approach(value,std::clamp(target,0.,1.),std::min(dt,.1),10.);
        };
        burden=follow(burden,total/12000.);
        legLoad=follow(legLoad,legs/4500.);
        armLoad=follow(armLoad,arms/1050.);
    }
    double armFreedom()const{return 1.-.19*burden-.12*armLoad;}
    double landingDepth()const{return (14.+5.*burden)*compression();}
    double braceDepth()const{return burden*(1.9*battle+1.6*guard+2.6*settle);}
    double stance()const{return burden*(1.-air)*(1.2+1.7*battle+.9*guard+1.4*compression());}
    // The capsule drives the trajectory. Only the local pose changes here.
    void flight(double dt,bool falling,double vertical){
        if(!std::isfinite(dt+vertical) || dt<=0)return;
        dt=std::min(dt,.1);
        if(falling){
            if(!airborne){
                lead=foot(true).offset>=foot(false).offset?1.:-1.;
                fallSpeed=0;
                landing=0;
            }
            fallSpeed=std::max(fallSpeed,-vertical);
            air=approach(air,1.,dt,21.);
            tuck=approach(tuck,.16+.84*ease((vertical+355.)/345.),dt,15.-4.*legLoad);
        }else{
            if(airborne){
                landing=ease((fallSpeed-65.)/450.);
                landTime=0;
            }
            landTime+=dt;
            air=approach(air,0.,dt,33.);
            tuck=approach(tuck,0.,dt,36.);
        }
        airborne=falling;
    }
    double compression()const{
        const double sink=.09+.025*burden;
        return landing*ease(landTime/sink)*(1.-ease((landTime-sink)/(.24+.14*burden)));
    }
    void advance(double dt,double speed,double unit,double x,double y,bool low,bool fighting,double raised,double recoil,bool grounded=true){
        if(!std::isfinite(dt+speed+unit+x+y+raised+recoil) || dt<=0 || unit<=0)return;
        dt=std::min(dt,.1);
        clock=std::fmod(clock+dt,60.);
        const double v=std::max(0.,speed)/unit;
        // Velocity lag gives the body time to lean into starts and sit back on stops.
        const double along=v*x;
        pace=approach(pace,along,dt,6.-1.8*burden);
        drive=approach(drive,std::clamp((along-pace)/210.,-1.,1.),dt,14.);
        settle=approach(settle,impact,dt,9.-3.5*burden);
        const double target=ease((v-3.)/85.);
        const double blend=low?0.:ease((v-175.)/295.);
        const double prev=weight;
        // Set down the free foot first, then gather the supporting foot.
        if(!grounded || fighting || low || v>3.){
            if(stopTime<.37){
                resume[0]=foot(false);resume[1]=foot(true);
                restart=0.;
            }
            stopTime=1.;
        }else if(stopTime<.37){
            stopTime+=dt/(1.+.21*burden);
        }else if(prev>.18 && battle<.05){
            last[0]=foot(false);last[1]=foot(true);
            restart=1.;
            supportRight=last[1].lift<last[0].lift ||
                (last[1].lift==last[0].lift && last[1].offset>last[0].offset);
            stopTime=dt;
            stopWeight=prev;
        }
        restart=std::min(1.,restart+dt/.11);
        if(prev<.01 && target>.01)phase=contact*.5;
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
        const double span=std::clamp(77.+.4*v-14.*blend-30.*crouch,78.,310.);
        // Reduce the stride and increase cadence together to keep the stance foot anchored.
        const double shortened=span*(1.-(.065*burden+.05*legLoad)*(1.-.55*crouch));
        cycle=approach(cycle,shortened,dt,16.);
        contact=std::clamp((68.-15.*run-11.*crouch)/cycle,.5-.33*run+.055*crouch,.604+.04*crouch)+.023*burden;
        phase=std::fmod(phase+v*dt/cycle,1.);
        hand=approach(hand,stride(false).arm,dt,27.-11.*armLoad);
        shield=approach(shield,guard,dt,16.);
    }
    void turn(double dt,double angle){
        if(dt>0 && std::isfinite(angle))shoulder=approach(shoulder,angle,std::min(dt,.1),19.-6.*burden);
    }
    double braking()const{
        return stopWeight*(1.-ease(stopTime/.37));
    }
    Step foot(bool right)const{
        Step s=stride(right);
        if(restart<1.){
            const auto& from=resume[right?1:0];
            const double k=ease(restart);
            s.offset=from.offset+(s.offset-from.offset)*k;
            s.pitch=from.pitch+(s.pitch-from.pitch)*k;
            s.lift=from.lift+(s.lift-from.lift)*k;
            s.planted=s.lift<.001;
        }
        if(stopTime>=.37)return s;
        const bool support=right==supportRight;
        const Step& start=last[right?1:0];
        const double delay=support?.16:0.;
        const double t=std::clamp((stopTime-delay)/(support?.21:.16),0.,1.);
        const double keep=1.-ease(t);
        const double arc=16.*t*t*(1.-t)*(1.-t);
        s.offset=start.offset*keep;
        s.lift=start.lift*(support?1.-ease(stopTime/.075):keep)+arc*std::min(5.,.26*std::abs(start.offset));
        s.pitch=start.pitch*keep;
        s.planted=s.lift<.001;
        return s;
    }
    Step stride(bool right)const{
        const double p=std::fmod(phase+(right?.5:0.),1.);
        const double half=.5*cycle*contact;
        const double arm=-std::cos(Tau*(p-.5*contact+.25));
        const double heel=11.-8.*run-6.*crouch, toe=19.+12.*run-7.*crouch;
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
        const double lift=(1.-.18*legLoad)*(10.+24.*run)*(1.-.4*crouch)*arch*(1.+.62*run*(1.-2.*u));
        return {weight*x,weight*lift,weight*(-toe+(toe+heel)*ease((u-.24)/.7)-arch*(9.+15.*run)*(1.-u)),weight*arm,false};
    }
    // The rear heel follows a strike while the ball of the foot stays planted.
    double pivot(double hit,double follow)const{
        return battle*(1.-weight)*(1.-guard)*(1.-crouch)*std::clamp(.8*hit+follow,0.,1.);
    }
    double ready()const{
        return battle*(1.-weight)*(1.-guard)*std::sin(Tau*clock*.6);
    }
    double sway()const{return (supportRight?1.:-1.)*2.7*braking()-weight*(2.5-1.25*run)*std::cos(Tau*(phase-contact*.5));}
    double bounce()const{
        const double wave=std::cos(2.*Tau*(phase-contact*.5));
        return weight*(1.-.52*crouch)*(-5.5-2.8*run-2.2*burden+(3.6-6.2*run)*(1.-.34*burden)*wave);
    }
    double breath()const{return .72*std::sin(Tau*clock*.3)*(1.-weight);}
};
}
