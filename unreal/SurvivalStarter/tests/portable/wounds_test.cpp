#include "SurvivalWounds.h"
#include "SurvivalLocomotion.h"
#include "SurvivalNightMesh.h"
#include "SurvivalArrowAnchor.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>

int main(){
    using namespace DzWound;
    State wounds;
    assert(impact(40,Zone::Head)==70 && impact(40,Zone::Body)==40);
    wounds.apply(Zone::LeftLeg);
    wounds.tick(2);
    wounds.apply(Zone::Arm);
    wounds.apply(Zone::RightLeg);
    assert(wounds.side==1 && wounds.pace()==.6f && wounds.outgoing(40)==30 && wounds.outgoing(0)==0);
    wounds.tick(5);
    assert(wounds.pace()==.6f && wounds.outgoing(40)==40);
    wounds.tick(1);
    assert(wounds.side==-1 && wounds.pace()==1);
    auto root=std::filesystem::path(__FILE__).parent_path().parent_path().parent_path();
    const char* names[]={"tarantula","werewolf","horned-demon","antler-wraith"};
    for(int id=0;id<4;id++){
        std::ifstream in(root/"Content"/(std::string(names[id])+".dzb"),std::ios::binary);
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)),{});
        DzBestiary::Mesh mesh;
        assert(mesh.Load(bytes.data(),bytes.size()) && DzNight::sculpt(mesh,id));
        const auto form=DzNight::rig(id);
        bool seen[5]{};
        for(int side:{-1,0,1}){
            DzSickle::Stride cycle;cycle.limp=side;
            DzLocomotion::advance(cycle,form,.1f,140,0,0,false);
            DzBestiary::Matrix bones[128]{};
            mesh.Sample(0,.15f,bones);
            DzLocomotion::animate(bones,id,cycle,{},false,[](DzRag::V){return 0.f;});
            for(unsigned j=0;j<mesh.Bones;j++)for(float x:bones[j].M)assert(std::isfinite(x));
            std::vector<DzForge::V> pos;
            for(auto& vert:mesh.Vertices){
                float p[3]{},n[3]{};
                DzBestiary::Skin(vert,bones,p,n);
                pos.push_back({p[0],p[1],p[2]});
            }
            if(side!=-1)continue;
            // Front-facing probes in the sampled moving pose, across all four shipped meshes.
            constexpr int samples[4][5][2]={
                {{0,15},{0,20},{-10,35},{10,40},{-5,25}},
                {{0,30},{0,135},{-5,55},{0,65},{-25,120}},
                {{0,65},{0,180},{0,85},{5,70},{-30,170}},
                {{0,85},{0,140},{0,65},{0,60},{-10,110}}};
            for(auto& yz:samples[id]){
                int y=yz[0],z=yz[1];
                DzArrow::Anchor hit;
                for(size_t t=0;t<mesh.Indices.size();t+=3){
                    int a=mesh.Indices[t],b=mesh.Indices[t+1],c=mesh.Indices[t+2];
                    hit.test(a,b,c,pos[a],pos[b],pos[c],{120,double(y),double(z)},{-1,0,0});
                }
                if(hit.depth<1e9)seen[int(skin(form,mesh.Vertices[hit.a],mesh.Vertices[hit.b],mesh.Vertices[hit.c],hit.u,hit.v))]=true;
            }
        }
        for(bool found:seen)assert(found);
    }
}
