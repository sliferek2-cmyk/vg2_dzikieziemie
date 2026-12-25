#include "SurvivalSentinelMesh.h"
#include "SurvivalPackDuel.h"
#include <cassert>
#include <cmath>

using namespace DzSentinel;
/** A spent or blocked fighter cannot keep retrying every frame. */
void restrictions(){
    Recovery r;float energy=19;
    assert(!r.due(3,1) && !r.due(-1,1) && r.due(0,1.65f) && !r.due(2,1.65f));
    assert(!r.start(true,energy) && energy==19);
    energy=60;assert(!r.start(true,energy));
    r.reset();assert(!r.start(false,energy) && energy==60);
    r.reset();assert(r.start(true,energy) && energy==40);
    assert(!r.land(0));r.step(1.2f);assert(r.land(55) && !r.window);
    r.reset();assert(!r.start(true,energy) && !r.step(.1f));
    r.tick(6,false);r.reset();assert(r.start(true,energy));
    r.step(2);assert(r.land(144) && !r.land(144));
    r.tick(2,false);DzPlayerFall::Assault a;
    r.announce(a,100,energy);assert(a.shield && !r.counter);
}
/** Three live opponents. Simulate a bash, floor contacts, missed finish and defended or open counter. */
void encounter(int hz,bool parry){
    Fighter f[3];DzNight::Enemy b[3];DzPack::Group group;
    for(int i=0;i<3;i++){f[i].equip(i,b[i]);group.ids[i]=i;}
    group.count=3;
    auto& guard=f[1];auto& r=guard.recovery;
    DzSword::Bash bash;DzFinish::Down down;float energy=100;
    DzSword::Targets targets{{{80,148,0,true},{108,0,0,true},{80,-148,0,true}}};
    assert(bash.begin(energy) && bash.tick(.17f) && bash.pick(targets)==1 && down.begin(true,108));
    DzBestiary::Mesh mesh;Pose pose{};build(mesh,guard,b[1],0,pose);
    Body body;launch(body,pose,{-1,0,0},125);
    float travel=0,dt=1.f/hz;int steps=0;bool missed=false;
    for(int k=1;k<3*hz;k++){
        down.tick(dt);r.tick(dt,false);
        if(r.due(1,down.remaining))assert(r.start(true,guard.energy));
        auto d=r.step(dt);travel+=d;
        for(auto& q:body.nodes){q.p.X+=d;q.old.X+=d;}
        while(steps<90*k/hz){
            ++steps;
            if(r.motion.active)backwardRoll(body,r.motion.rollTime/DzPlayerFall::RollDuration,0);
            body.step([](V,V& p,float radius,V& n){
                if(p.Z>=radius)return false;
                p.Z=radius;n={0,0,1};return true;
            });
        }
        if(!missed && k*dt>=1.52f){
            auto hip=body.nodes[Pelvis].p;
            assert(!down.finish(Cut::Down,{108+travel-hip.X,-hip.Y,hip.Z-92,true}));missed=true;
        }
        if(r.land(travel))break;
    }
    assert(missed && r.window>0 && std::abs(travel-144)<.01 && body.nodes[Skull].p.Z>145);
    DzPack::View snap{};float x=108+travel;
    for(int k=0;k<2*hz;k++){
        auto& brain=b[1];bool tell=brain.Telegraph;
        snap[1]={x,1,true,true,tell};
        assert(group.choose(snap,dt)==1);
        r.tick(dt,tell);auto intent=brain.decide(dt,x,1,true);
        if(!tell && brain.Telegraph)r.announce(guard.assault,x,guard.energy);
        if(intent==DzCombat::Intent::Chase)x-=brain.speed(x)*dt;
        group.finish(brain.Telegraph,brain.Delay<=0);
        if(intent==DzCombat::Intent::Bite){
            assert(r.counter && !guard.assault.shield && !r.window);
            int loss=brain.defend(1,parry,.14f,energy);
            brain.recordDefense(loss);brain.contact(loss,energy);
            assert(loss==(parry?0:17) && brain.Stunned==parry);
            r.tick(dt,false);assert(!r.counter);return;
        }
    }
    assert(false);
}
/** Verify recovery at three frame rates. */
int main(){
    restrictions();
    for(int rate:{30,60,120})for(bool parry:{false,true})encounter(rate,parry);
}
