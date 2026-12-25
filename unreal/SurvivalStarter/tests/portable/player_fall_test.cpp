#include "SurvivalSentinelMesh.h"
#include <cassert>
using namespace DzPlayerFall;
/** Check cost, warning, contact, defence and cooldown. */
void shieldTest(){
    Assault a;float e=19;
    a.choose(100,e);assert(!a.shield);
    e=100;a.choose(151,e);assert(!a.shield);
    a.choose(150,e);a.tick(.2f,true,0);
    assert(e==80 && a.extension==1 && a.connects(150,true,true));
    assert(!a.connects(151,true,true) && !a.connects(100,false,true) && !a.connects(100,true,false));
    a.tick(.3f,false,0);a.choose(100,e);assert(!a.shield && !a.extension && e==80);
    a.tick(6,false,0);a.choose(99,e);assert(a.shield);
}
/** Validate input boundaries, exhaustion and failed executions. */
void timingTest(){
    for(int i=0;i<4;i++){
        State s;float e=19;DzSword::Target p{100,0,0,i!=0};
        if(i==1)p.forward=200;
        if(i==2)p={100,100,0,true};
        s.begin();s.tick(.60f,true,e,true,p);s.begin();assert(s.canRise() && !s.escaped);
        e=20;s.tick(.78f,true,e,true,p);assert(!s.canRise() && e==20 && s.stroke()>.7f);
        assert(s.tick(.16f,false,e,i!=3,p)==Event::Miss);
        assert(s.tick(.9f,false,e,true,p)==Event::Standing);
        assert(s.tick(1,true,e,true,p)==Event::None);
    }
}
/** Resolve simultaneous shield attempts against one physical player. */
void fight(int rate,bool escape){
    using namespace DzSentinel;
    Fighter actors[4];DzNight::Enemy brains[4];State s;float energy=100;
    for(int i=0;i<4;i++)actors[i].equip(i,brains[i]);
    for(int i=0;i<3;i++){
        float reserve=100;auto& a=actors[i].assault;a.choose(103,reserve);
        if(a.connects(103,true,true))s.begin();
    }
    assert(s.active);
    DzBestiary::Mesh mesh;Pose pose{};build(mesh,actors[3],brains[3],0,pose);
    Body body;launch(body,pose,{-1,0,0},125);
    int steps=0;
    for(int k=1;k<=3*rate;k++){
        while(steps<k*90/rate){
            ++steps;
            if(s.escaped)backwardRoll(body,s.rollTime/RollDuration,s.retreat());
            body.step([](V,V& p,float r,V& n){
                if(p.Z>=r)return false;
                p.Z=r;n={0,0,1};return true;
            });
        }
        auto hip=body.nodes[Pelvis].p;
        auto event=s.tick(1.f/rate,escape && k==rate*4/5,energy,true,{103-hip.X,-hip.Y,hip.Z-92,true});
        if(!s.active){
            assert(event==(escape?Event::Standing:Event::Lethal));
            assert(energy==(escape?80:100));
            if(escape){
                assert(s.retreat()==RollDistance && hip.X< -135 && hip.Z>75);
                assert(body.nodes[Skull].p.Z>145);
                auto& b=brains[1];b.recordDefense(0);
                DzSword::Targets targets{};targets[1]={103+s.retreat(),0,0,true};
                assert(!DzSword::eligible(targets[1]));
                targets[1].forward-=123;
                DzCombat::Action a;DzSword::Sweep sweep;
                assert(a.Begin(DzCombat::Item::WoodenSword,energy));sweep.begin();
                int hits=0;float hp=b.Health;
                for(int j=0;j<rate;j++){
                    a.Step(1.f/rate,a.Equipped,false,false,energy);
                    if(sweep.step(a,targets).count){b.wound(b.swordDamage(),false);hits++;}
                }
                assert(hits==1 && hp-b.Health==39 && energy==66 && b.RiposteTime==0);
            }
            return;
        }
    }
    assert(false);
}
/** A blocked retreat or late key never grants invulnerability. */
void blocked(){
    for(float t:{.59f,.8f,1.08f}){
        State s;s.begin();float e=100;
        DzSword::Target p{110,0,-70,true};
        auto start=s.tick(t,true,e,true,p);
        assert((start==Event::Rise)==(t==.8f));
        assert(s.tick(1.53f-t,false,e,true,p)==Event::Lethal);
    }
}
/** Exercise frame-rate independence. */
int main(){
    shieldTest();timingTest();blocked();
    for(int hz:{30,60,120})for(bool rise:{false,true})fight(hz,rise);
}
