#include "SurvivalSwordSweep.h"
#include "SurvivalPackDuel.h"
#include <cassert>
#include <cstdio>

namespace SweepTest {
using namespace DzSword;
/** Check exact centre, terminal poses, range and hard exclusion planes. */
void geometry(){
    assert(angle(Phase::Windup,0)==HalfArc);
    assert(angle(Phase::Recover,0)==0);
    assert(angle(Phase::Recover,.2f)==-HalfArc);
    assert(eligible({215,0,0,true}) && !eligible({215.1f,0,0,true}));
    assert(!eligible({-10,0,0,true}) && !eligible({90,0,111,true}));
    assert(!eligible({200,0,100,true}) && !eligible({90,0,0,false}));
    assert(eligible({100,0,110,true}));
}
/** Do not hit on the return stroke, through cover or after switching equipment. */
void exclusions(){
    Sweep s;Action a;float energy=100;
    Targets t{{{40,160,0,true},{80,0,0,false},{-70,0,0,true}}};
    assert(a.Begin(Item::WoodenSword,energy));s.begin();
    for(int k=0;k<30;k++){
        a.Step(.02f,Item::WoodenSword,false,false,energy);
        assert(s.step(a,t).count==0);
        if(k==12)t[1].visible=true;
    }
    assert(!s.open && s.mask==0);
    assert(a.Begin(Item::WoodenSword,energy));s.begin();
    a.Step(.1f,Item::StoneKnife,false,false,energy);
    assert(!s.step(a,t).count && !s.open);
    assert(a.Begin(Item::StoneKnife,energy));s.begin();
    assert(!s.step(a,t).count && !s.open);
}
/** Resolve three lethal hits by slot even as each death removes the current target. */
void combat(int fps,int cover){
    DzEco::World w;w.seed();DzPack::Group g;
    for(int i=3;i<6;i++){assert(g.join(w,i));w.animals[i].brain.Health=26;}
    Targets t{{{125,-132,0,true},{138,0,0,!cover},{120,123,0,true}}};
    Sweep s;Action a;
    float energy=14;assert(a.Begin(Item::WoodenSword,energy));s.begin();
    assert(energy==0 && !a.Begin(Item::WoodenSword,energy));
    int order=3,hits=0;
    for(int k=0;k<fps;k++){
        a.Step(1.f/fps,Item::WoodenSword,false,false,energy);
        const auto batch=s.step(a,t);
        for(int j=0;j<batch.count;j++){
            int slot=batch.list[j].slot;assert(slot<order);order=slot;
            int id=g.ids[slot];assert(id==3+slot);
            assert(w.animals[id].brain.wound(Stats(a.Equipped).Damage,false));
            assert(g.leave(w,id,true));hits++;
        }
    }
    assert(!s.open && hits==3-cover && w.kills==hits && g.count==cover);
    if(cover)assert(g.ids[1]==4 && w.animals[4].brain.Health==26);
}
/** Hits remain consumed when a moving enemy crosses the blade twice, until a fresh action. */
void repeat(){
    Targets t{{{100,130,0,true},{},{}}};
    Action a;Sweep s;float energy=28;int hits=0;
    for(int turn=0;turn<2;turn++){
        assert(a.Begin(Item::WoodenSword,energy));s.begin();
        for(int frame=0;frame<40;frame++){
            t[0].right=frame<10?130:-130;
            a.Step(.02f,Item::WoodenSword,false,false,energy);
            hits+=s.step(a,t).count;
        }
        assert(hits==turn+1);
    }
    assert(energy==0);
}
}
/** Regression cases include slow frames that cross the whole right half in one tick. */
int main(){
    SweepTest::geometry();SweepTest::exclusions();SweepTest::repeat();
    for(int fps:{4,10,24,30,50,60,120,240})for(int wall:{0,1})SweepTest::combat(fps,wall);
    std::puts("PASS sword sweep: order, cover, 3 kills, 2 kills, one payment and repeat exclusion");
}
