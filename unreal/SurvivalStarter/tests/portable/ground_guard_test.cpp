#include "SurvivalSentinelMesh.h"
#include <cassert>
using namespace DzSentinel;
using DzPlayerFall::Ground;
/** Cover missing equipment, available routes, facing, and insufficient energy. */
void limits(){
    Ground g;float e=50;
    for(int i=0;i<3;i++)g.prepare(.3f,i!=0,i!=1,i!=2,e);
    assert(!g.lift && !g.advance(.2f,true,e,90,1,true));
    g.prepare(.2f,true,true,true,e);
    assert(!g.block(false,true,1,e) && !g.block(true,false,1,e) && !g.block(true,true,-1,e));
    e=11;assert(!g.block(true,true,1,e));
    e=21;assert(g.block(true,true,1,e) && !g.block(true,true,1,e));
    assert(!g.advance(.2f,true,e,100,1,true) && e==9);
    e=40;g.prepare(.5f,true,true,true,e);assert(!g.advance(.2f,true,e,90,1,true));
}
/** A paid kick can miss at impact and never hits twice. */
void reach(){
    for(int i=0;i<4;i++){
        Ground g;float e=50;g.prepare(.2f,true,true,true,e);assert(g.block(true,true,1,e));
        assert(!g.advance(.1f,true,e,90,1,true));
        assert(g.advance(.05f,true,e,i==1?150:115,i==2?0:1,i!=3)==(i==0));
        assert(!g.advance(.1f,true,e,110,1,true) && e==28);
    }
}
/** Run a trapped guard or player through physical fall, contact, kick and recovery. */
void encounter(bool guard,int hz){
    Fighter f[4];DzNight::Enemy brain[4];for(int i=0;i<4;i++)f[i].equip(i,brain[i]);
    int id=guard?1:3;DzBestiary::Mesh mesh;Pose pose{};
    build(mesh,f[id],brain[id],0,pose);Body body;launch(body,pose,{-1,0,0},125);
    float e=60,dt=1.f/hz;int steps=0,hits=0;
    Ground g;DzPlayerFall::State state;state.begin();
    DzFinish::Down down;assert(down.begin(true,102));
    auto route=DzPlayerFall::chooseRoute(false,[](DzPlayerFall::Route){return false;});
    for(int k=1;k<=hz*2;k++){
        down.tick(dt);g.prepare(dt,route==DzPlayerFall::Route::Blocked,true,k>hz,e);
        auto hip=body.nodes[Pelvis].p;
        DzSword::Target p{102-hip.X,-hip.Y,hip.Z-92,true};
        if(guard && k*dt>=1.52f && g.age<0)assert(g.block(down.finish(Cut::Down,p),true,1,e));
        if(!guard)assert(state.tick(dt,false,e,true,p,&g,1)!=DzPlayerFall::Event::Lethal);
        if(g.age==0)assert(body.nodes[Boss].p.Z>hip.Z+24);
        hits+=g.advance(dt,g.age>.07f,e,102,1,true);
        while(steps<k*90/hz){
            ++steps;groundPose(body,g.lift,g.extension());
            body.step([](V,V& p,float radius,V& n){
                if(p.Z>=radius)return false;
                p.Z=radius;n={0,0,1};return true;
            });
        }
    }
    assert(hits==1 && e==38 && g.spent && !g.extension());
}
/** Test both roles at common simulation rates. */
int main(){
    limits();reach();
    for(int hz:{30,60,120})for(bool guard:{false,true})encounter(guard,hz);
}
