#include "SurvivalRagdoll.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
using namespace DzRag;
/** Check momentum, friction limits, a receding object and an imposed platform velocity. */
void exchangeTest(){
    V n{1,0,0},v{-100,80,0};
    auto result=collide(v,{},n,.5f,.25f);
    assert(length(result.velocity*2+result.impulse-v*2)<.001f);
    assert(std::abs(result.velocity.X-result.impulse.X*.25f)<.001f);
    assert(result.velocity.Y>0 && result.velocity.Y<80);
    assert(length(collide(n,{},n,1,1).impulse)==0);
    assert(length(collide({},n,n,1,0).velocity-n)<.001f);
    assert(length(collide({},n,n,0,1).impulse)==0);
    assert(std::abs(collide({-1,100,0},{},n,1,0).impulse.Y-.58f)<.001f);
}
/** Replay a lethal hit on the shipped mesh against a box sliding along the hit axis. */
float boxTest(const DzBestiary::Mesh& mesh,int form,float mass){
    M pose[128];mesh.Sample(0,.3f,pose);
    Body body;body.start(Species(form),pose,mesh.Bones,{-1,0,0},48);
    float face=-110,v=0;
    for(int tick=0;tick<270;++tick){
        face+=v*Dt;v*=.94f;
        body.advance([&](Particle& p,float inv){
            if(p.p.Z<p.radius){
                V d=p.p-p.old;p.p.Z=p.radius;
                p.old=p.p-V{d.X,d.Y,0}*.79f;
            }
            if(p.p.X>=face+p.radius || p.p.Z>105+p.radius)return;
            auto hit=collide((p.p-p.old)*(1/Dt),{v,0,0},{1,0,0},inv,1/mass);
            v+=hit.impulse.X/mass;
            p.p.X=face+p.radius;
            p.old=p.p-hit.velocity*Dt;
        });
    }
    assert(std::isfinite(face));
    return -110-face;
}
/** Ensure every creature transfers more displacement to the light obstacle. */
int main(){
    exchangeTest();
    int form=0;
    for(auto file:{"tarantula.dzb","werewolf.dzb","horned-demon.dzb","antler-wraith.dzb"}){
        std::ifstream in(std::filesystem::path(__FILE__).parent_path().parent_path().parent_path()/"Content"/file,std::ios::binary);
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)),{});
        DzBestiary::Mesh mesh;
        assert(mesh.Load(bytes.data(),bytes.size()));
        float light=boxTest(mesh,form,8),heavy=boxTest(mesh,form,120);
        printf("%s 8kg %.2f cm 120kg %.2f cm\n",file,light,heavy);
        assert(light>heavy && heavy>0);
        ++form;
    }
}
