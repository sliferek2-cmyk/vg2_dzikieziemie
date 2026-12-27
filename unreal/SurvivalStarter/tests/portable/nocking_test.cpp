#include "SurvivalNocking.h"
#include <cassert>
#include <iostream>
using namespace DzCombat;
int main(){
    for(const auto w:{Item::HuntingBow,SurvivalInventory::BowAt(0),SurvivalInventory::BowAt(9)}){
        for(int fps:{30,60,120}){
            for(float release:{.05f,.24f,.75f,1.3f}){
                Action a;float energy=100,queued=-1,dt=1.f/fps;
                assert(a.Begin(w,energy));
                int shots=0;
                for(int frame=1;frame<fps*2;++frame){
                    const auto e=DzNock::advance(a,queued,dt,w,frame*dt<release,true,energy);
                    auto m=DzNock::sample(a.Mode,a.Time,a.Power,Stats(w).Recovery);
                    if(a.Mode==Phase::Draw && a.Time<DzNock::Seat)assert(m.pull==0);
                    if(e==Event::Fire){
                        assert(frame*dt>=DzNock::Ready-.001);
                        assert(std::abs(a.Power-std::min(1.f,release/1.1f))<.035);
                        ++shots;
                    }
                }
                assert(shots==(release<.15f?0:1));
                assert(energy==100-shots*Stats(w).Cost);
            }
        }
        for(int reason=0;reason<3;++reason){
            Action a;float energy=100,queued=-1;
            assert(a.Begin(w,energy));
            assert(DzNock::advance(a,queued,.25f,w,false,true,energy)==Event::None);
            if(reason==2)energy=0;
            assert(DzNock::advance(a,queued,.68f,reason==0?Item::WoodenSword:w,false,reason!=1,energy)==Event::None);
            assert(queued<0 && a.Mode==Phase::Idle);
        }
    }
    std::cout<<"Nocking, quick shot, cancellation and stamina OK\n";
}
