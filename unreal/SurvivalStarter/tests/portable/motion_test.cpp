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
                    assert(b.lift==0 && b.pitch==0);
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
}
