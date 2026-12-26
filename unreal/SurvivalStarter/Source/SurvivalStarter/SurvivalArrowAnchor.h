#pragma once
#include "SurvivalForgeModel.h"

namespace DzArrow {
using DzForge::V;
inline double dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
// Choose the nearest surface along the incoming line, including skin outside
// the collision capsule. A grazing capsule hit uses its nearest skin vertex.
struct Anchor {
    int a=-1,b=-1,c=-1;
    double u=0,v=0,depth=1e9,dist=1e9;
    V position(V A,V B,V C)const{return A+(B-A)*u+(C-A)*v;}
    void test(int i,int j,int k,V A,V B,V C,V origin,V unit,double minDepth=-95.){
        const auto e=B-A,f=C-A,n=cross(e,f);
        if(dot(n,n)<1e-8)return;
        if(depth==1e9){
            const auto delta=A-origin;
            const auto d=dot(delta,delta);
            if(d<dist){dist=d;a=i;b=j;c=k;}
        }
        const auto p=cross(unit,f);
        const double det=dot(e,p);
        if(std::abs(det)<1e-8)return;
        const auto t=origin-A;
        const double y=dot(t,p)/det;
        if(y<0 || y>1)return;
        const auto q=cross(t,e);
        const double z=dot(unit,q)/det;
        if(z<0 || y+z>1)return;
        const double along=dot(f,q)/det;
        if(along>=minDepth && along<depth){
            a=i;b=j;c=k;depth=along;u=y;v=z;
        }
    }
};
}
