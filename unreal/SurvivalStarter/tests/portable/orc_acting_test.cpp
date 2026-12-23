#include "SurvivalOrcActing.h"
#include "SurvivalSentinelMesh.h"
#include <cassert>
#include <fstream>
#include <iterator>
using namespace DzIron;
/** Verify onset, interruption, a clean parry, healing, recovery and relaxation on death. */
static void channels(){
    assert(easeFace(-1)==0 && easeFace(.5f)==.5f && easeFace(2)==1);
    Acting a;
    a.step(0,82,false,false,0);
    a.step(.04f,82,true,false,0);
    a.step(.2f,82,true,false,0);
    assert(a.face.anger>.9f && a.face.roar>.65f && a.face.pain==0);
    a.step(.04f,52,false,false,0);
    a.step(.08f,52,false,false,0);
    assert(a.face.pain>.95f && a.face.anger==0 && a.face.roar==0);
    a.step(1,60,false,false,0);
    assert(a.face.jaw==0 && a.face.pain==0);
    a.step(.04f,0,true,true,0);
    a.step(1,0,true,true,0);
    assert(a.face.jaw>.15f && a.face.jaw<.4f); // Final breath is still audible at one second.
    a.step(.32f,0,false,true,0);
    assert(a.face.roar==0 && a.face.squint==1 && a.face.jaw<.15f);
}
/** Test the mandible pivot, stable upper teeth and eye compression. */
static void attachments(){
    V axis{5,0,74},tip{20,5,71};
    assert(length(hinge(axis,1)-axis)<.001f);
    assert(std::abs(length(hinge(tip,1)-axis)-length(tip-axis))<.001f);
    for(int tag=0;tag<4;++tag){
        V p=tag==1?V{16,4,79.5f}:tip,n{1,0,0};
        feature(p,n,tag,{0,1,0,1,1});
        if(tag==1)assert(p.Z<78.8f);
        else if(tag==0)assert(p.Z==tip.Z);
        else assert(p.Z<tip.Z-2);
        assert(std::abs(length(n)-1)<.001f);
    }
}
/** Exercise all sparse targets through live combat and prone skinning on the licensed mesh. */
int main(){
    channels();attachments();
    std::ifstream file("Content/IronOrc.dzb",std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});
    for(int rank=0;rank<3;rank++){
        Bust b;assert(b.load(bytes.data(),bytes.size()));sculpt(b,rank);
        auto shapes=prepareFace(b,rank);
        assert(!shapes.empty() && shapes.size()<b.samples.size());
        Fighter fighter;DzNight::Enemy enemy;fighter.equip(rank,enemy);fighter.ironBust=fighter.orc=true;
        Pose pose{};DzBestiary::Mesh mesh;
        build(mesh,fighter,enemy,0,pose);
        int tags[4]={};
        for(auto& v:mesh.Vertices)if(v.Joint[0]==Helmet)tags[v.Joint[1]]++;
        assert(tags[0]==5*176 && tags[1]==6*176 && tags[2]==3*176 && tags[3]==176);
        Body body;launch(body,pose,{-1,0,0},125);
        auto physical=frames(body);
        float excursion=0;
        for(auto& m:shapes){
            const auto v=b.samples[m.index];
            assert(length(perform(v,m,{}).p-v.p)<.001f);
            auto jaw=target(v,{0,0,1,1,0},rank);
            assert(length(jaw.p-m.open.p)<.001f);
            excursion=std::max(excursion,length(jaw.p));
            for(Expression e:{Expression{1,0,.9f,1,.25f},Expression{0,1,0,.62f,1}}){
                auto a=perform(v,m,e);
                auto q=place(a,pose,&physical);
                assert(std::isfinite(length(q.p)) && length(q.n)>.99f && length(q.t)>.99f);
                assert(std::abs(dot(a.n,a.t))<.001f);
            }
        }
        assert(excursion>4 && excursion<9);
        assert(length(gesture({0,0,0},{1,0,1,1,0},rank))==0);
    }
}
