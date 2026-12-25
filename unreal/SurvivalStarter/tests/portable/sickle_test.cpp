#include "SurvivalSickle.h"
#include "SurvivalNightMesh.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <cstdio>
namespace SickTest {
using namespace DzSickle;
/** Test both unreachable extremes, rotation pivots, timing and mirrored paths. */
void geometry(){
    assert(ramp(.5f,0,1)==.5f);
    V a{1,2,3},b{4,5,6};
    auto m=aim({1,0,0},{0,1,0},a,b);
    assert(length(Apply(m,a+V{1,0,0})-(b+V{0,1,0}))<.001f);
    for(V p:{V{},V{500,0,0},V{3,5,10}}){
        auto knee=solve({},p,{1,0,0},40,46);
        assert(std::abs(length(knee)-40)<.001f && std::abs(length(p-knee)-46)<.001f);
    }
    assert(std::abs(target(a,1,First).Y-1)<.01f);
    assert(std::abs(target(a,-1,Second).Y+1)<.01f);
}
/** Check late cover, early parry and normal combat over variable frame rates. */
void combat(int fps,bool parry,bool evade){
    DzNight::Enemy brain;brain.select(Id);
    Drive drive;float energy=100;int hits=0;
    for(int i=0;i<fps*2;++i){
        float dt=1.f/fps;
        auto move=brain.decide(dt,115,1,!evade || !brain.Combo);
        drive.advance(brain,dt);
        if(move==DzCombat::Intent::Bite){
            ++hits;
            assert(std::abs(drive.time-(hits==1?First:Second))<dt*2+.002f);
            brain.contact(brain.defend(1,parry,.02f,energy),energy);
        }
        if(parry)assert(drive.time<.81f);
    }
    assert(hits==(parry||evade?1:2));
    if(parry)assert(drive.weight==0);
}
/** Verify attachment continuity, planted ankles and skinned vertex bounds on the actual model. */
void replay(){
    std::ifstream in(std::filesystem::path(__FILE__).parent_path().parent_path().parent_path()/"Content/tarantula.dzb",std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)),{});
    DzBestiary::Mesh mesh;
    assert(mesh.Load(bytes.data(),bytes.size())&&DzNight::sculpt(mesh,Id));
    M a[128],base[128];float low=100,step=0,maxReach=0;V prev{};
    for(int i=0;i<=160;++i){
        float t=i*.01f;
        mesh.Sample(0,t/3,base);mesh.Sample(0,t/3,a);
        pose(a,{t,1,true,false});
        for(bool right:{false,true})for(int row=0;row<4;++row){
            auto l=DzTarantula::Left[row];
            if(right){l.Knee.Y*=-1;l.Ankle.Y*=-1;l.First+=15;}
            int f=l.First;
            assert(length(Apply(a[f],l.Knee)-Apply(a[f+1],l.Knee))<.08f);
            assert(length(Apply(a[f+1],l.Ankle)-Apply(a[f+2],l.Ankle))<.08f);
            if(row)assert(length(Apply(a[f+2],l.Ankle)-Apply(base[f+2],l.Ankle))<.15f);
        }
        V tip=Apply(a[24],{122,38,25});
        if(i)step=std::max(step,length(tip-prev));
        prev=tip;maxReach=std::max(maxReach,tip.X);
        for(auto& v:mesh.Vertices){
            float p[3]{},n[3]{};DzBestiary::Skin(v,a,p,n);
            low=std::min(low,p[2]);
            for(float q:p)assert(std::isfinite(q));
        }
    }
    printf("lowest %.2f step %.2f reach %.2f\n",low,step,maxReach);
    assert(low>-.5f && step<15 && maxReach>130);
}
}
/** Run numerical and gameplay regressions together. */
int main(){
    SickTest::geometry();
    for(int fps:{10,30,60,120})for(bool parry:{true,false})for(bool evade:{true,false})SickTest::combat(fps,parry,evade);
    SickTest::replay();
}
