#include "SurvivalNightMesh.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <cstdio>
using namespace DzNight;
/** Exercise each modifier independently of the presentation layer. */
void abilities(){
    Enemy e;float energy=100;
    e.select(4);e.contact(e.profile().Damage,energy);
    assert(e.pulse(.5f)==0 && e.pulse(.6f)==3 && e.pulse(2)==6 && e.pulse(1)==0);
    e.select(9);e.wound(40,false);auto hp=e.Health;e.contact(e.profile().Damage,energy);assert(e.Health>hp);
    e.select(14);hp=e.Health;e.wound(20,false);assert(e.Health==hp-10);
    e.wound(35,false);assert(e.Broken && e.Health==hp-45);
    e.select(19);auto speed=e.speed(730);e.wound(e.Health*.6f,false);assert(e.speed(730)>speed);
    e.select(24);e.contact(e.profile().Damage,energy);assert(energy==68);
    e.select(29);assert(e.contact(e.profile().Damage,energy)==540);
    e.select(34);e.wound(30,false);hp=e.Health;e.pulse(3);assert(e.Health==hp);e.pulse(2);assert(e.Health==hp+4);
    e.select(39);assert(e.decide(.01f,100,1,true)==Intent::Warn);assert(e.decide(2,100,1,true)==Intent::Bite && e.Combo);
    assert(e.decide(.4f,100,1,true)==Intent::Bite && !e.Combo);
    e.select(39);e.decide(.01f,100,1,true);e.decide(2,100,1,true);e.contact(0,energy);
    assert(!e.Combo && !e.Telegraph && e.decide(.5f,100,1,true)==Intent::Rest);
    e.select(44);hp=e.Health;e.wound(40,true);assert(e.Health==hp-14);
    e.select(49);assert(!e.wound(900,false) && e.Returned);assert(e.wound(900,true) && !e.wound(1,true));
    e.select(4);assert(e.speed(340)>e.speed(700));e.select(5);e.pulse(.25f);assert(e.flank(400)>0);
    e.select(6);assert(e.flank(400)<0 && e.flank(200)==0);
    e.select(7);e.decide(.01f,90,1,true);e.decide(2,90,1,true);assert(e.retreat());
    e.select(8);speed=e.speed(500);e.pulse(1.7f);assert(e.speed(500)>speed);
    assert(cycle(0,-1)==67 && cycle(67,1)==0 && cycle(67,5)==4);
    assert(channel(-4)==0 && channel(270)==255 && rig(-1)==Species::Spider);
}
/** Validate closed shaft geometry, unit weights and degenerate face rejection. */
void geometry(){
    Mesh m;Sculpt builder{m,{255,190,20}};
    builder.face(1,{},{},{},{});assert(m.Vertices.empty());
    builder.shaft(1,{},{0,0,10},2,1,{90,90,90});assert(m.Vertices.size()==96);
    builder.horn(2,{},{0,1,1},{0,4,0},2);assert(m.Vertices.size()>192);
    for(const auto& v:m.Vertices)assert(v.Weight[0]==1);
    assert(!sculpt(m,-1) && !sculpt(m,4));
}
/** Test construction primitives and reject unsupported donor rigs. */
void originalGeometry(){
    Mesh m;
    assert(!DzTen::build(m,53) && !DzTen::build(m,64) && !DzTen::build(m,54));
    DzTen::Maker maker{m,0,DzRag::Bind[2],DzTen::skin[0],DzTen::light[0]};
    maker.form(3,{0,0,0},{0,0,8},3,2,{80,70,60});
    assert(m.Vertices.size()==176 && m.Indices.size()==864);
    maker.bulb(5,{1,2,3},{1,2,3},maker.glow,true);
    assert(m.Vertices.back().Color[3]==255 && m.Vertices.back().Joint[0]==5);
    maker.spike(1,{0,0,0},{0,0,7},1,maker.hide);
    maker.segment(1,2,3,maker.hide);
    assert(m.Vertices.size()==704);
    for(auto& v:m.Vertices){
        float* n=v.Normal;
        assert(std::abs(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]-1)<.001f);
    }
}
/** Load a shipped asset from the game tree. */
Mesh loadRig(int type){
    const char* names[]={"tarantula","werewolf","horned-demon","antler-wraith"};
    std::ifstream in(std::filesystem::path(__FILE__).parent_path().parent_path().parent_path()/"Content"/(std::string(names[type])+".dzb"),std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)),{});
    Mesh m;assert(m.Load(data.data(),data.size()));return m;
}
/** Exercise all vertices with an animated or simulated palette. */
void verify(const Mesh& mesh,const DzRag::M* palette){
    for(auto& v:mesh.Vertices){
        float p[3]{},n[3]{};DzBestiary::Skin(v,palette,p,n);
        for(int j=0;j<3;++j)assert(std::isfinite(n[j]) && std::abs(p[j])<1500);
    }
}
/** Replay selection, pursuit, blocking, defeat and physical fall for every entry. */
int main(){
    abilities();geometry();originalGeometry();
    std::set<std::string> names;
    std::set<uint64_t> shapes;
    for(int type=0;type<4;++type){
        auto base=loadRig(type);
        for(int id=0;id<Count;++id){
            if(int(rig(id))!=type)continue;
            Enemy e;e.select(id);
            auto mesh=base;assert(sculpt(mesh,id) && mesh.Valid());
            if(id<4){assert(mesh.Vertices.size()==base.Vertices.size());continue;}
            if(id<54 || id>=64)assert(mesh.Vertices.size()>base.Vertices.size());
            else assert(mesh.Vertices.size()>5000 && mesh.Indices.size()>15000 && int(e.Ability)==id-54);
            names.insert(List[id-4].Name);
            uint64_t hash=1469598103934665603ull;
            for(size_t j=id<54?base.Vertices.size():0;j<mesh.Vertices.size();++j)
                for(float x:mesh.Vertices[j].Position)hash=(hash^uint64_t(int(x*100)))*1099511628211ull;
            shapes.insert(hash);
            DzRag::M pose[128]{},fall[128]{};
            for(int clip=0;clip<3;++clip){mesh.Sample(clip,.5f,pose);verify(mesh,pose);}
            assert(e.decide(.01f,900,1,true)==Intent::Chase);
            assert(e.decide(.01f,100,1,true)==Intent::Warn);
            assert(e.decide(2,100,1,false)==Intent::Rest);
            e.decide(3,100,1,true);assert(e.decide(2,100,1,true)==Intent::Bite);
            float energy=100;assert(e.defend(1,true,.1f,energy)==0 && energy<100);
            e.contact(0,energy);assert(e.Poison==0);
            int awards=0;
            for(int j=0;j<30;++j)awards+=int(e.wound(27,j%2));
            assert(awards==1 && e.Health==0);
            DzRag::Body b;b.start(e.Form,pose,mesh.Bones,{-1,0,0},27);
            for(int j=0;j<180;++j)b.step([](DzRag::V,DzRag::V& p,float r,DzRag::V& n){
                if(p.Z>=r)return false;
                p.Z=r;n={0,0,1};return true;
            });
            b.skin(pose,fall);verify(mesh,fall);
        }
    }
    assert(names.size()==64 && shapes.size()==64);
    printf("PASS: %zu distinct night meshes, 64 encounters, 4 legacy rigs\n",shapes.size());
}
