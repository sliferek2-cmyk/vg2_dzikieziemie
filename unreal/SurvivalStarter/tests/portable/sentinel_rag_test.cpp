#include "SurvivalSentinelMesh.h"
#include <cassert>
#include <cstdio>

namespace SentinelChecks {
using namespace DzSentinel;
/** A solid horizontal floor; the ledge variant adds a low step behind the victim. */
struct Ground {
    bool raised=false;
    bool operator()(V,V& p,float radius,V& n)const{
        const float h=raised && p.X< -45?14.f:0.f;
        if(p.Z>=radius+h)return false;
        p.Z=h+radius;n={0,0,1};return true;
    }
};
/** Verify capture continuity for every attached piece and both weapons. */
void capture(){
    for(int i=0;i<3;i++){
        Fighter fighter;DzNight::Enemy b;fighter.equip(i,b);
        fighter.watch(b,Cut::Up,true);fighter.tick(.12f,b,120);
        DzBestiary::Mesh mesh;Pose pose{};
        build(mesh,fighter,b,120,pose);
        Body body;launch(body,pose,{-1,0,0},125);
        assert(body.nodes.size()==JointCount && body.parts.size()==PieceCount);
        bool seen[PieceCount]={};
        auto rotations=frames(body);
        for(auto& v:mesh.Vertices){
            assert(v.Joint[0]<PieceCount);seen[v.Joint[0]]=true;
            V p,n;skinVertex(v,rotations,p,n);
            const auto* x=v.Position;
            assert(length(p-V{x[0],x[1],x[2]})<.002f && std::abs(length(n)-1)<.002f);
        }
        for(bool attached:seen)assert(attached);
    }
}
/** Check directional collapse, floor contacts, equipment constraints and recovery. */
void collapse(bool raised,float side){
    Fighter f;DzNight::Enemy b;f.equip(1,b);
    DzBestiary::Mesh mesh;Pose pose{};build(mesh,f,b,0,pose);
    Body body;launch(body,pose,unit({-1,side,0}),165);
    Ground floor{raised};
    for(int i=0;i<175;i++){
        body.step(floor);
        for(const auto& q:body.nodes)assert(q.p.Z>=q.radius-.001f && std::isfinite(length(q.p)));
    }
    const auto& nodes=body.nodes;
    assert(nodes[Chest].p.Z<64 && nodes[Chest].p.Y*side>0);
    assert(std::abs(length(nodes[RGrip].p-nodes[Tip].p)-104)<4);
    assert(std::abs(length(nodes[RimA].p-nodes[RimC].p)-76)<4);
    auto m=shieldFrame(body);
    assert(length(Apply(m,pose[LGrip])-nodes[LGrip].p)<.01f);
    for(int i=0;i<43;i++){recover(body,.48f-i*Dt);body.step(floor);}
    assert(nodes[Chest].p.Z>110 && nodes[Skull].p.Z>145);
}
/** Three live members share a shield sweep. Only the downed victim can be executed. */
void encounter(){
    DzSword::Bash bash;DzFinish::Down down;float energy=100;
    DzSword::Targets candidates{{{90,117,0,true},{99,0,0,true},{90,-117,0,true}}};
    Fighter f[3];DzNight::Enemy b[3];for(int i=0;i<3;i++)f[i].equip(i,b[i]);
    assert(bash.begin(energy) && bash.tick(.17f) && bash.pick(candidates)==1);
    assert(down.begin(true,99));f[1].cancel();
    DzBestiary::Mesh mesh;Pose pose{};build(mesh,f[1],b[1],0,pose);
    Body body;launch(body,pose,{-1,0,0},125);
    for(int i=0;i<90;i++){body.step(Ground{});down.tick(Dt);}
    const V hip=body.nodes[Pelvis].p;
    candidates[1]={99-hip.X,-hip.Y,hip.Z-92,true};
    assert(DzFinish::nearest(candidates)==1 && down.finish(Cut::Down,candidates[1]));
    auto distant=candidates[1];distant.forward+=100;
    assert(!down.finish(Cut::Down,distant));
    assert(!down.finish(Cut::Right,candidates[1]));
    assert(b[1].wound(2*b[1].Health,false));
    const auto before=body.nodes[Chest];
    finishImpulse(body,{-43,0,-210});
    assert(length(body.nodes[Chest].p-before.p)==0 && body.nodes[Chest].old.Z>before.old.Z);
    for(int i=0;i<145;i++)body.step(Ground{});
    assert(body.nodes[Chest].p.Z<55 && body.elapsed>2.4f);
    assert(b[0].Health==82 && b[1].Health==0 && b[2].Health==82);
}
}
/** Run binding, terrain and full encounter regressions. */
int main(){
    using namespace SentinelChecks;
    capture();
    for(float side:{-.35f,.35f})for(bool ledge:{true,false})collapse(ledge,side);
    encounter();std::puts("PASS: 24-node guard, shield, sword, ledge, recovery and execution");
}
