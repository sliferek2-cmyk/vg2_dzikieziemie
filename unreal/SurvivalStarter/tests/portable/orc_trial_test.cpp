#include "SurvivalSentinelMesh.h"
#include <cassert>
#include <set>
using namespace DzSentinel;
/** Check individual attachments, blade reach and normals before testing combat. */
static void checkGear(){
    DzBestiary::Mesh mesh;
    DzTen::Maker maker{mesh,0,nullptr,{},{}};
    V x{1,0,0},y{0,1,0},z{0,0,1};
    snarl(maker,{},1);
    assert(mesh.Vertices.size()==14*176);
    creases(maker,{},complexions[1],1,1);
    assert(mesh.Vertices.size()==20*176);
    mesh.Vertices.clear();mesh.Indices.clear();
    forged(maker,{},x,y);
    assert(mesh.Vertices.size()==20 && mesh.Indices.size()==36);
    assert(mesh.Vertices.back().Position[0]==104);
    gauntlet(maker,Blade,{},x,z);
    auto count=mesh.Vertices.size();
    assert(count==20+10*176);
    reinforce(maker,{},x,y,z);
    assert(mesh.Vertices.size()==count+28*176);
    for(auto& v:mesh.Vertices){
        auto n=v.Normal;
        assert(std::abs(length({n[0],n[1],n[2]})-1)<.001f);
    }
}
/** Test bind coordinates, stable animated topology and every attachment after knockdown. */
int main(){
    checkGear();
    std::set<size_t> variants;
    for(int id=0;id<4;id++){
        Fighter f;DzNight::Enemy b;f.equip(id,b);
        DzBestiary::Mesh mesh;Pose pose{};
        build(mesh,f,b,0,pose);auto human=mesh.Vertices.size();auto initial=pose;
        f.orc=true;build(mesh,f,b,0,pose);
        assert((mesh.Vertices.size()>human)==(id<3));
        if(id<3){
            assert(complexions[id].Y<=72);
            int scarsFound=0,plates=0;
            for(const auto& v:mesh.Vertices){
                if(v.Joint[0]==Helmet)assert(std::abs(v.Position[1])<23);
                if(v.Joint[0]==Helmet && v.Color[0]==157)++scarsFound;
                if(v.Joint[0]==Torso && v.Color[0]==85)++plates;
            }
            assert(scarsFound>0 && plates>0);
        }
        if(id<3)variants.insert(mesh.Vertices.size());
        for(int i=0;i<JointCount;i++)assert(length(pose[i]-initial[i])<.001f);
        auto faces=mesh.Indices;auto count=mesh.Vertices.size();
        bool tiles[4]={};
        for(const auto& v:mesh.Vertices){
            auto uv=orcUV(v);
            for(float q:uv)assert(q>0 && q<1 && std::abs(q-.5f)>.015f);
            tiles[int(uv[0]*2)+int(uv[1]*2)*2]=true;
        }
        if(id<3)for(bool t:tiles)assert(t);
        b.Telegraph=true;b.Delay=.1f;f.step=.8f;
        build(mesh,f,b,180,pose);assert(mesh.Indices==faces && mesh.Vertices.size()==count);
        Body body;launch(body,pose,{-1,0,0},125);
        for(int i=0;i<110;i++)body.step([](V,V& p,float r,V& n){
            if(p.Z>=r)return false;
            p.Z=r;n={0,0,1};return true;
        });
        auto basis=frames(body);
        for(const auto& v:mesh.Vertices){
            V p,n;skinVertex(v,basis,p,n);
            assert(std::isfinite(length(p)) && std::isfinite(length(n)));
        }
    }
    assert(variants.size()==3);
}
