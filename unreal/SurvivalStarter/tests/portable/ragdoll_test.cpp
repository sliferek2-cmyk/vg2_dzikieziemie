#include "SurvivalRagdoll.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <cstdio>
using namespace DzRag;
/** Check vector and rigid mapping utilities, including a half turn. */
void geometry(){
    V x{1,0,0},y{0,1,0};
    assert(dot(x,y)==0 && cross(x,y).Z==1 && length(unit(x*2))==1);
    assert(length(swing(x,y,x)-y)<.001f && length(swing(x,x*(-1),x)+x)<.001f);
    Body b;b.add(x,1);b.add(y,1);b.bone(0,1,0,1);
    b.nodes[1].p=y*4;b.project(b.links[0]);
    assert(std::abs(length(b.nodes[0].p-b.nodes[1].p)-std::sqrt(2.f))<.001f);
}
/** Drop each shipped rig onto flat ground, a slope, steps and a barrier. */
void replay(int form,const char* file){
    std::ifstream in(std::filesystem::path(__FILE__).parent_path().parent_path().parent_path()/"Content"/file,std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)),{});
    DzBestiary::Mesh mesh;
    assert(mesh.Load(bytes.data(),bytes.size()));
    M pose[128],out[128]{};
    mesh.Sample(0,.3f,pose);
    for(int scene=0;scene<4;++scene){
        Body body;body.start(Species(form),pose,mesh.Bones,{-1,0,0},48);
        body.skin(pose,out);
        for(unsigned i=0;i<mesh.Bones;++i)for(int j=0;j<12;++j)assert(std::abs(out[i].M[j]-pose[i].M[j])<.01f);
        int contacts=0;
        auto sweep=[&](V,V& p,float r,V& n){
            if(scene==3 && p.X< -110+r){p.X=-110+r;n={1,0,0};++contacts;return true;}
            float floor=scene==1?-.22f*p.X:scene==2?std::max(0.f,std::floor(-p.X/38)*12):0;
            if(p.Z>=floor+r)return false;
            p.Z=floor+r;n=unit({scene==1?.22f:0.f,0,1});++contacts;return true;
        };
        for(int i=0;i<360;++i)body.step(sweep);
        body.skin(pose,out);
        assert(contacts>0);
        if(!form)assert(length(body.nodes[2].p-body.nodes[5].p)<37);
        if(form && scene==2)assert(body.nodes[1].p.Z>body.nodes[0].p.Z+6);
        if(form && scene==3)assert(body.nodes[1].p.X> -92);
        for(auto q:body.nodes)assert(q.p.Z>=(scene==1?-.22f*q.p.X:0)+q.radius-1 && length(q.p)<1000);
        for(unsigned i=0;i<mesh.Bones;++i)for(float v:out[i].M)assert(std::isfinite(v));
        printf("%d %d hip %.1f %.1f chest %.1f %.1f\n",form,scene,body.nodes[0].p.X,body.nodes[0].p.Z,body.nodes[1].p.X,body.nodes[1].p.Z);
    }
}
/** Exercise all four rigs end to end. */
int main(){
    geometry();
    replay(0,"tarantula.dzb");replay(1,"werewolf.dzb");replay(2,"horned-demon.dzb");replay(3,"antler-wraith.dzb");
}
