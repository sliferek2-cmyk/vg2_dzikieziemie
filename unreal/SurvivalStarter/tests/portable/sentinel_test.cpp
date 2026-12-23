#include "SurvivalSentinelMesh.h"
#include <cassert>
#include <cmath>

using namespace DzSentinel;
/** A defender cannot see through cover, guard from behind or attack while parrying. */
void openings(){
    Fighter f;DzNight::Enemy b;f.equip(1,b);
    assert(b.Health==82 && f.energy==60);
    assert(sector(Cut::Down,1)==Cut::Up && sector(Cut::Up,1)==Cut::Down);
    assert(sector(Cut::Auto,1)==Cut::Left && sector(Cut::Auto,-1)==Cut::Right);
    f.watch(b,Cut::Left,false);assert(f.hold==0);
    f.watch(b,Cut::Left,true);f.tick(.1f,b,120);
    assert(f.lift()>.95f && f.receive(b,26,-1,Cut::Left)==26);
    b.Telegraph=true;f.tick(.02f,b,0);assert(f.hold==0);
    f.watch(b,Cut::Right,true);assert(f.intent==Reply::Open);
    b.Telegraph=false;f.energy=0;f.tick(.5f,b,0);
    f.watch(b,Cut::Right,true);assert(f.intent==Reply::Open);
    f.equip(0,b);f.watch(b,Cut::Right,true);f.cancel();
    assert(f.hold==0 && !f.blade.held);
}
/** Validate fixed mesh topology through guards, movement, lunges and falls. */
void model(){
    DzBestiary::Mesh mesh;
    size_t vertices=0,indices=0;
    for(int rank=0;rank<3;rank++){
        Fighter f;DzNight::Enemy b;f.equip(rank,b);
        for(int frame=0;frame<6;frame++){
            if(frame==1)f.watch(b,Cut::Up,true);
            if(frame==3){b.Telegraph=true;b.Delay=.05f;}
            f.tick(.08f,b,120);
            build(mesh,f,b,120,frame>3?(frame-3)*.5f:0);
            if(!vertices){vertices=mesh.Vertices.size();indices=mesh.Indices.size();}
            assert(vertices>1000 && vertices==mesh.Vertices.size() && indices==mesh.Indices.size());
            for(int index:mesh.Indices)assert(index>=0 && size_t(index)<vertices);
            for(auto& v:mesh.Vertices)for(int j=0;j<3;j++)
                assert(std::isfinite(v.Position[j]) && std::isfinite(v.Normal[j]));
        }
    }
}
/** Replay one paid sweep against a shield, a committed attacker and a swordsman. */
void encounter(){
    using namespace DzSword;
    Fighter f[3];DzNight::Enemy b[3];
    for(int i=0;i<3;i++){
        f[i].equip(i,b[i]);b[i].Telegraph=i==1;
        f[i].watch(b[i],Cut::Left,true);
    }
    Targets targets{{{90,116,0,true},{140,0,0,true},{90,-116,0,true}}};
    float stamina=100;Action a;Sweep sweep;
    assert(a.Begin(Item::WoodenSword,stamina));sweep.begin();
    int hits=0;
    for(int frame=0;frame<28;frame++){
        a.Step(.02f,Item::WoodenSword,false,false,stamina);
        for(int i=0;i<3;i++)f[i].tick(.02f,b[i],0);
        auto contacts=sweep.step(a,targets);
        for(int j=0;j<contacts.count;j++){
            const int i=contacts.list[j].slot;
            const float amount=f[i].receive(b[i],26,1,Cut::Left);
            if(amount>0)b[i].wound(amount,false);
            ++hits;
        }
    }
    assert(hits==3 && stamina==86);
    assert(b[0].Health==76 && b[1].Health==56 && b[2].Health==82);
    assert(f[0].result==Reply::Shield && f[1].result==Reply::Open && f[2].result==Reply::Blade);
}
/** Run rules, geometry and encounter verification. */
int main(){openings();model();encounter();}
