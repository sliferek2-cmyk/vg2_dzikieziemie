#include "SurvivalStride.h"
#include "SurvivalNightMesh.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>
namespace StrideTest {
using namespace DzSickle;
/** A diagonal pair swings against the other pair and switches to lateral travel. */
void gait(){
    Stride s;s.tick(.25f,76,76,0,false);
    assert(step(s,0,true).Z>10 && step(s,0,false).Z==0);
    assert(step(s,1,true).Z==0 && step(s,0,true).X==0);
    s.hit({0,-4,0});assert(s.push.Y==-1 && s.shock==1);
    s.tick(.2f,200,0,350,true);assert(s.air==1 && s.pitch==1 && step(s,1,true).Z==0);
    s.tick(.1f,0,0,0,false);assert(s.land==1 && s.air==0);
    s.tick(.5f,0,0,0,false);assert(!s.land && !s.shock);
}
/** Validate normal reach, a dodge, cover, and a shield parry after launching. */
void attack(int mode){
    DzNight::Enemy b;b.select(Id);b.Delay=0;
    assert(!pounce(b,300,false) && !pounce(b,244,true) && !pounce(b,391,true));
    assert(pounce(b,300,true) && !pounce(b,300,true));
    int hits=0;float energy=100;
    for(int i=0;i<145;i++){
        auto move=b.decide(1.f/120,mode==1?190:130,1,mode!=2);
        if(move==DzCombat::Intent::Bite){
            ++hits;b.contact(b.defend(1,mode==3,.05f,energy),energy);
        }
    }
    assert(hits==(mode==0?2:mode==3?1:0));
}
/** Exercise all eight chains on the game mesh over a ramp, jumps and impacts. */
void terrain(){
    std::ifstream in(std::filesystem::path(__FILE__).parent_path().parent_path().parent_path()/"Content/tarantula.dzb",std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)),{});
    DzBestiary::Mesh mesh;
    assert(mesh.Load(bytes.data(),bytes.size())&&DzNight::sculpt(mesh,Id));
    M bones[128]{};Stride s;Drive drive;
    for(int i=0;i<180;i++){
        if(i==120)s.hit({-1,0,0});
        s.tick(1.f/60,120,0,300-i*4.f,i>=60&&i<96);
        mesh.Sample(0,0,bones);pose(bones,drive);
        int probes=0;
        stride(bones,s,drive,[&](V p){++probes;return .35f*p.X+6.f*std::sin(p.Y*.05f);});
        assert(probes==8);
        for(int j=0;j<8;j++){
            auto l=DzTarantula::Left[j%4];
            if(j>=4){l.First+=15;l.Knee.Y*=-1;l.Ankle.Y*=-1;}
            M* a=bones+l.First;
            assert(length(Apply(a[0],l.Knee)-Apply(a[1],l.Knee))<.2f);
            assert(length(Apply(a[1],l.Ankle)-Apply(a[2],l.Ankle))<.2f);
        }
    }
}
}
/** Run all state and full mesh regressions. */
int main(){
    StrideTest::gait();for(int i=0;i<4;i++)StrideTest::attack(i);StrideTest::terrain();
}
