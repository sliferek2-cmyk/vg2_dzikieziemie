#include "SurvivalSentinelMesh.h"
#include <cassert>
#include <cmath>
using namespace DzSentinel;
using DzPlayerFall::Route;

/** Exercise every combination of wall, available shoulders and preference. */
void routes(){
    for(int mask=0;mask<8;mask++)for(bool right:{false,true}){
        int visited=0;
        auto route=DzPlayerFall::chooseRoute(right,[&](Route candidate){
            int bit=1<<(int(candidate)+1);
            assert(!(visited&bit));visited|=bit;
            return (mask&bit)!=0;
        });
        if(mask&2)assert(route==Route::Back && visited==2);
        else if(mask==5)assert(route==(right?Route::Right:Route::Left));
        else if(mask==1)assert(route==Route::Left);
        else if(mask==4)assert(route==Route::Right);
        else assert(route==Route::Blocked && visited==7);
    }
    Recovery r;float energy=60;
    assert(!r.start(false,energy) && energy==60);
    DzPlayerFall::State hero;hero.begin();
    hero.tick(.8f,false,energy,true,{});
    assert(!hero.escaped && energy==60);
}
/** Resolve the same shoulder roll in stationary and moving capsule frames. */
void simulate(bool guard,int side,int hz){
    Fighter f;DzNight::Enemy b;f.equip(guard?1:3,b);
    DzBestiary::Mesh mesh;Pose pose{};build(mesh,f,b,0,pose);
    Body body;launch(body,pose,{-1,0,0},125);
    DzPlayerFall::State hero;hero.begin();
    DzFinish::Down down;assert(down.begin(true,109));
    float dt=1.f/hz,travel=0,energy=60;
    int steps=0;bool missed=false,stood=false,inverted=false;
    for(int k=1;k<=hz*3;k++){
        down.tick(dt);
        auto hip=body.nodes[Pelvis].p;
        DzSword::Target p{109-hip.X,-hip.Y-(guard?side*travel:0),hip.Z-92,true};
        auto& r=f.recovery;
        if(guard){
            if(r.due(1,down.remaining))assert(r.start(true,energy));
            float d=r.step(dt);travel+=d;
            for(auto& q:body.nodes){q.p.Y-=side*d;q.old.Y-=side*d;}
            stood=r.land(travel);
        }else{
            auto e=hero.tick(dt,k==hz*4/5,energy,true,p);
            assert(e!=DzPlayerFall::Event::Lethal);
            travel=hero.retreat();stood=e==DzPlayerFall::Event::Standing;
        }
        if(!missed && k*dt>=1.52f){
            assert(std::abs(p.right)>100 && !down.finish(Cut::Down,p));missed=true;
        }
        auto& motion=guard?r.motion:hero;
        while(steps<90*k/hz){
            ++steps;
            if(motion.escaped)shoulderRoll(body,motion.rollTime/DzPlayerFall::RollDuration,guard?0:travel,side);
            body.step([](V,V& p,float radius,V& n){
                if(p.X< -125+radius){p.X=-125+radius;n={1,0,0};return true;}
                if(p.Z>=radius)return false;
                p.Z=radius;n={0,0,1};return true;
            });
            if(motion.escaped && body.nodes[RShoulder].p.Y<body.nodes[LShoulder].p.Y)inverted=true;
        }
        if(stood)break;
    }
    assert(missed && stood && inverted && energy==40 && std::abs(travel-144)<.01f);
    assert(body.nodes[Skull].p.Z>145 && std::abs(body.nodes[Pelvis].p.Y-(guard?0:side*144))<7);
    if(guard)assert(f.recovery.window>0);
}
/** Verify both shoulders at three simulation rates. */
int main(){
    routes();
    for(bool guard:{true,false})for(int sign:{-1,1})for(int hz:{30,60,120})simulate(guard,sign,hz);
}
