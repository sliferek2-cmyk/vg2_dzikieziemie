#include "SurvivalOrcFaces.h"
#include "SurvivalSentinelMesh.h"
#include "SurvivalIronOrc.h"
#include <cassert>
#include <fstream>
#include <iterator>
using namespace DzIron;
/** Reject truncated and corrupted payloads and exercise all imported vertices in live and fallen poses. */
int main(){
    std::ifstream file("Content/IronOrc.dzb",std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(file)),{});
    Bust bust;
    assert(!bust.load(nullptr,0) && !data.empty());
    assert(!bust.load(data.data(),data.size()-1));
    data.back()^=128;
    assert(!bust.load(data.data(),data.size()));
    data.back()^=128;
    assert(bust.load(data.data(),data.size()));
    for(int id=0;id<3;++id){
        DzNight::Enemy enemy;Fighter fighter;
        fighter.equip(id,enemy);fighter.orc=true;
        Pose base{},pose{};DzBestiary::Mesh mesh;
        build(mesh,fighter,enemy,0,base);
        fighter.ironBust=true;
        build(mesh,fighter,enemy,0,pose);
        int features=0;
        for(auto& v:mesh.Vertices)if(v.Joint[0]==Helmet)++features;
        assert(features==13*176);
        for(int i=0;i<JointCount;i++)assert(length(base[i]-pose[i])<.001f);
        Body body;launch(body,pose,{-1,0,0},125);
        for(int i=0;i<85;i++)body.step([](V,V& p,float r,V& n){
            if(p.Z>=r)return false;
            p.Z=r;n={0,0,1};return true;
        });
        auto physical=frames(body);
        auto individual=bust;
        sculpt(individual,id);
        for(auto v:individual.samples){
            auto live=place(v,pose,nullptr),fallen=place(v,pose,&physical);
            assert(live.p.Z>78 && live.p.Z<181 && std::isfinite(length(fallen.p)));
            assert(std::abs(dot(fallen.n,fallen.t))<.001f);
            assert(length(fallen.t)>.999f && length(fallen.n)>.999f);
        }
    }
}
