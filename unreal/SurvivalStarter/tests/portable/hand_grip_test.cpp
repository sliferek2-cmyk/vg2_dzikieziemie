#include "SurvivalHands.h"
#include <cassert>
#include <iostream>
int main(){
    for(int tier=-1;tier<3;++tier){
        DzHarness::Mesh rest;
        DzHands::build(rest,0,tier,0x71412f,DzHarness::colours[tier<0?0:tier]);
        for(int i=1;i<=20;++i){
            DzHarness::Mesh mesh;
            DzHands::build(mesh,i*.05,tier,0x71412f,DzHarness::colours[tier<0?0:tier]);
            assert(mesh.indices==rest.indices && mesh.vertices.size()==rest.vertices.size());
            for(int n:mesh.indices)assert(n>=0 && n<int(mesh.vertices.size()));
            for(auto& v:mesh.vertices)assert(DzForge::length(v.pos)<12.);
            if(i==20){
                const int start=(tier<0?2:3)*220, stride=170+35*(tier<0?1:3);
                assert(int(mesh.vertices.size())==start+5*stride);
                for(int j=0;j<4;++j){
                    auto point=[&](int k){return mesh.vertices[start+j*stride+k].pos;};
                    assert(point(0).y>2 && point(80).x>2 && point(160).y<-2);
                    for(int n=0;n<170;++n){
                        auto p=point(n);
                        assert(std::hypot(p.x,p.y)>1.42);
                    }
                }
                assert(mesh.vertices[start+4*stride+160].pos.y<-3.8);
            }
        }
    }
    std::cout<<"Grip geometry and topology OK\n";
}
