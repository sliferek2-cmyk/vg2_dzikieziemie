#include "SurvivalMotion.h"
#include <cassert>
#include <cmath>
int main(){
    using namespace DzMotion;
    for(double dt:{1./30,1./60,1./120})for(double unit:{155./175.,1.,195./175.}){
        for(double speed:{120.,180.,360.,600.}){
            Motion g;
            for(int i=0;i<200;++i)g.advance(dt,speed,unit,1,0,false,false,0,0);
            int contacts=0,flight=0;
            for(int i=0;i<400;++i){
                auto a=g.foot(false);
                g.advance(dt,speed,unit,1,0,false,false,0,0);
                auto b=g.foot(false),c=g.foot(true);
                assert(std::abs(b.arm+c.arm)<1.e-6);
                assert(b.lift>=0 && b.lift<45 && std::abs(g.bounce())<13);
                if(a.planted && b.planted){
                    ++contacts;
                    assert(std::abs((b.offset-a.offset)*unit+dt*speed)<.02);
                    if(g.phase/g.contact>.23 && g.phase/g.contact<.68)assert(b.pitch==0);
                    assert(b.lift==0 && b.pitch>=-31. && b.pitch<=11.);
                }
                if(!b.planted && !c.planted)++flight;
            }
            assert(contacts>0);
            if(speed==120.)assert(flight==0);
            if(speed==600.)assert(flight>0);
            for(int i=0;i<100;++i)g.advance(dt,0.,unit,0,0,false,true,1,0);
            assert(g.weight<.001 && g.battle>.99 && g.guard>.99);
            g.advance(dt,0.,unit,0,0,false,true,1,1);
            assert(g.impact>0 && g.impact<1);
        }
    }
    for(double speed:{140.,360.,600.}){
        Motion g;
        g.advance(.033,speed,1,1,0,false,true,0,0);
        assert(g.drive>0);
        for(int i=0;i<200;++i)g.advance(.033,speed,1,1,0,false,true,0,0);
        assert(std::abs(g.drive)<.001);
        for(double seam:{0.,g.contact}){
            g.phase=std::fmod(1.+seam-1.e-7,1.);
            auto a=g.foot(false);
            g.phase=seam+1.e-7;
            auto b=g.foot(false);
            assert(std::abs(a.pitch-b.pitch)<.001 && std::abs(a.offset-b.offset)<.001);
            assert(seam==0?b.pitch>0:b.pitch<0);
        }
        g.advance(.033,0,1,0,0,false,true,1,1);
        assert(g.drive<0);
        g.advance(.033,0,1,0,0,false,true,1,0);
        assert(g.settle>0);
        for(int i=0;i<100;++i)g.advance(.033,0,1,0,0,false,true,1,0);
        assert(std::abs(g.ready())<.001 && g.settle<.001 && std::abs(g.drive)<.001);
    }
    for(double dt:{1./30,1./60,1./120}){
        Motion g;
        for(int i=0;i<600;++i)g.advance(dt,600,1,1,0,false,true,0,0);
        assert(g.pivot(1,0)<.001);
        for(int i=0;i<1000;++i){
            g.phase=i*.001;
            auto s=g.foot(false);
            assert(s.offset<38. && s.offset>-50.);
            assert(std::hypot(s.offset,80.+g.bounce()-s.lift)<81.);
        }
        for(int i=0;i<600;++i)g.advance(dt,0,1,0,0,false,true,0,0);
        assert(g.pivot(0,0)==0 && g.pivot(1,0)>.79 && g.pivot(0,1)>.99);
        for(int i=0;i<600;++i)g.advance(dt,0,1,0,0,false,true,1,0);
        assert(g.pivot(1,0)<.001);
    }
    for(double dt:{1./30,1./60,1./120})for(double speed:{145.,360.,600.}){
        for(int p=0;p<32;++p){
            Motion g;
            for(int i=0;i<200;++i)g.advance(dt,speed,1,1,0,false,false,0,0);
            g.phase=p/32.;
            g.advance(dt,0,1,0,0,false,false,0,0);
            assert(g.braking()>0);
            const double held=g.foot(g.supportRight).offset;
            for(int i=0;i<.6/dt;++i){
                g.advance(dt,0,1,0,0,false,false,0,0);
                if(g.stopTime<.16)assert(g.foot(g.supportRight).offset==held);
                if(g.stopTime>.08 && g.stopTime<.37)
                    assert(g.foot(true).planted || g.foot(false).planted);
                assert(g.foot(true).lift>=0 && g.foot(false).lift>=0);
            }
            assert(g.braking()==0 && std::abs(g.foot(true).offset)<.02);
        }
        Motion g;
        for(int i=0;i<200;++i)g.advance(dt,speed,1,1,0,false,false,0,0);
        g.advance(dt,0,1,0,0,false,false,0,0);
        g.advance(dt,speed,1,1,0,false,false,0,0);
        assert(g.restart<1 && g.braking()==0);
        g.turn(dt,28.);
        g.advance(dt,0,1,0,0,false,true,1,0);
        assert(g.shield>0 && g.shield<g.guard && g.shoulder>0 && g.shoulder<28.);
        assert(g.braking()==0);
        for(int i=0;i<120;++i)g.turn(dt,0.);
        assert(std::abs(g.shoulder)<.001);
    }
    for(double dt:{1./30,1./60,1./120}){
        Motion g;
        for(int i=0;i<200;++i)g.advance(dt,135,1,1,0,false,false,0,0);
        const double full=g.cycle;
        for(int i=0;i<200;++i){
            g.advance(dt,135,1,1,0,true,false,0,0);
            assert(g.foot(true).planted || g.foot(false).planted);
        }
        assert(g.cycle<full-25 && g.crouch>.99 && g.run<.001);
        for(int i=0;i<150;++i)g.advance(dt,0,1,0,0,false,false,0,0);
        assert(g.crouch<.001);
        for(double v=420;v>=-420;v-=980*dt){
            g.flight(dt,true,v);
            g.advance(dt,0,1,0,0,false,false,0,0,false);
            if(std::abs(v)<45)assert(g.air>.98 && g.tuck>.9);
            assert(g.compression()==0 && g.braking()==0);
        }
        assert(g.tuck<.35);
        double peak=0;
        for(double time=0;time<.5;time+=dt){
            g.flight(dt,false,0);
            peak=std::max(peak,g.compression());
        }
        assert(peak>.72 && g.compression()==0 && g.air<.001);
        g.flight(dt,true,-42);
        g.flight(dt,false,0);
        assert(g.compression()==0);
    }
}
