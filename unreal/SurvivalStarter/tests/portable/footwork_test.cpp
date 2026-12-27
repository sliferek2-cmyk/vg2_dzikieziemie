#include "SurvivalFootwork.h"
#include <cassert>
#include <cmath>
using namespace DzCombat;
int main(){
    using namespace DzFoot;
    Taps tap;
    assert(!tap.update(.01f,1) && !tap.update(.03f,0) && tap.update(.19f,1));
    assert(!tap.update(.02f,1) && !tap.update(.15f,2) && !tap.update(.15f,1));
    assert(!select(true,true,true,true).chosen());
    for(int x=-1;x<=1;x++)for(int z=-1;z<=1;z++){
        const auto aim=select(x<0,x>0,z<0,z>0);
        assert(aim.side==x && aim.up==z);
        assert(inArc(aim,130,40) && inArc(aim,50,100)!=aim.diagonal());
        for(auto w:{Item::WoodenSword,Item::BattleAxe,Item::StoneAxe,Item::StoneMace,Item::StoneSpear,Item::WarChain,Item::Fists}){
            const auto stats=Stats(w);
            const auto load=pose(w,Phase::Windup,.43*stats.Contact,1,aim);
            const auto end=pose(w,Phase::Recover,.33*stats.Recovery,1,aim);
            if(x)assert(x*(end.y-load.y)>0);
            if(z)assert(z*(end.z-load.z)>0);
            const auto idle=pose(w,Phase::Idle,0,1,aim);
            assert(idle.x==0 && idle.y==0 && idle.z==0);
            for(float fps:{30.f,60.f,144.f}){
                Action a;Step step;float energy=100;
                assert(a.Begin(w,energy));step.start(w,true,energy);
                assert(!canBreak(a) && energy==92-stats.Cost);
                double distance=0;
                while(a.Mode==Phase::Windup){
                    distance+=step.travel(a,1.f/fps);
                    a.Step(1.f/fps,w,false,false,energy);
                }
                assert(std::abs(distance-64)<.001 && !canBreak(a));
                a.Time=.56f*stats.Recovery;assert(canBreak(a));
                assert(step.travel(a,1.f/fps)==0);
            }
        }
    }
    Step step;float low=7;step.start(Item::Fists,true,low);assert(!step.active && low==7);
    low=100;step.start(Item::HuntingBow,true,low);assert(!step.active && low==100);
}
