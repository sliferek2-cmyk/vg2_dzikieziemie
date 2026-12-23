#pragma once
#include "SurvivalOrcArmour.h"
#include "SurvivalAvatarModel.h"

/** Independent tailoring patterns in centimetres relative to the sentinel pelvis. */
namespace DzCuts {
using DzRag::V;
using DzRag::cross;
using DzRag::unit;
using DzRag::operator-;
using DzKit::Item;
/** An elliptical edge with optional fluting and pointed hem. */
struct Edge {float z,x,y,flare=0,drop=0;};
/** Pattern builder. Colour follows vertices through fitting and ragdoll skinning. */
struct Pattern {
    DzIron::Bust mesh;
    std::vector<V> dye;
    const SurvivalAvatar::Profile* profile;
    float offset;
    int segments;
    /** Fit the same reference points as the avatar's body and clothing. */
    V fit(V p)const{
        if(!profile)return p;
        const double h=profile->Value[SurvivalAvatar::Body]?174.813:160.542;
        const auto q=SurvivalAvatar::Fit(*profile,p.Y*h*.00495,4+p.X*h*.0049,h*(.501+p.Z*.00522));
        return {float(q.X),float(q.Y),float(q.Z)};
    }
    /** Shape each rim in the rest pose, including scalloped leather and metal ridges. */
    V point(Edge e,int i)const{
        const float a=6.283185307f*i/segments;
        const float r=1+e.flare*std::cos(8*a);
        return fit({e.x*r*std::cos(a),offset+e.y*r*std::sin(a),e.z-e.drop*std::abs(std::cos(a))});
    }
    /** Reuse rest-space UVs after fitting. Three wraps on the body, two on caps. */
    float tileU(int j)const{return float(j)*(offset==0?3.f:2.f)/segments;}
    /** Sew a pair of edges, preserving hard bevels and smooth longitudinal normals. */
    void band(Edge low,Edge high,V tint){
        for(int i=0;i<segments;i++){
            const int k=int(mesh.samples.size());
            for(int j:{i,i+1}){
                const V a=point(low,j),b=point(high,j);
                const V t=unit(point(low,j+1)-point(low,j-1));
                const V n=unit(cross(t,b-a));
                for(int end=0;end<2;++end){
                    const float z=end?high.z:low.z;
                    mesh.samples.push_back({end?b:a,n,tileU(j),z/48.f,t,1});
                    dye.push_back(tint);
                }
            }
            for(int id:{0,1,2,2,1,3})mesh.faces.push_back(k+id);
        }
    }
    /** Build the silhouette from separate, overlapping courses with raised borders. */
    void torso(int kind){
        if(kind==1){
            band({5,20,25,0,6},{37,21,28},{104,44,21});
            band({12,21,26},{18,21,27},{48,24,16});
            band({36,22,29},{51,19,26,0,6},{142,67,31});
            band({51,19,26,0,6},{57,11,15},{70,32,20});
        }else if(kind==2){
            for(int i=0;i<5;i++){
                const float z=6+8.f*i,w=i*.75f;
                band({z,22+w,28+w,.055f,4},{z+2,22+w,28+w,.055f,4},{245,170,70});
                band({z+2,22+w,28+w,.055f,4},{z+11,20+w,26+w,.03f,3},{167,83,32});
            }
            band({45,24,30,.03f,2},{55,17,24},{209,116,42});
            band({55,17,24},{58,12,15},{255,190,92});
        }else{
            band({3,24,29,0,4},{16,21,26},{66,76,89});
            band({15,22,27},{18,22,27},{169,155,118});
            band({17,22,27},{40,26,32,.045f},{102,121,145});
            band({40,26,32,.045f},{54,19,27},{135,150,167});
            band({54,19,27},{56,15,18},{50,62,81});
            band({56,15,18},{62,16,19},{113,129,150});
            band({62,16,19},{63,15,18},{202,180,132});
        }
    }
    /** Supple shoulder caps, articulated bronze lames or oversized iron pauldrons. */
    void shoulder(int kind){
        const int rows=kind==1?1:kind==2?3:2;
        const float w=kind==1?12.f:kind==2?15.f:18.f;
        const V base=kind==1?V{129,59,25}:kind==2?V{190,97,32}:V{86,101,125};
        for(int i=0;i<rows;i++){
            const float z=44-(rows-1-i)*7.f,r=w-i;
            band({z,r,r},{z+2,r,r},kind==1?V{60,29,18}:V{225,171,89});
            band({z+2,r,r},{z+10,r-2,r-2},base);
        }
        band({54,w-rows-1,w-rows-1},{kind==0?66.f:59.f,3,3},base);
        band({kind==0?66.f:59.f,3,3},{kind==0?67.f:60.f,.1f,.1f},{193,150,77});
    }
};
/** Keep edge trim brighter without multiplying the dark albedo by the original full tint. */
inline V modulation(V dye){
    const float l=dye.X>190?255.f:dye.X<72?106.f:202.f;
    return {l,l,l};
}
/** Generate one detachable piece only on equipment changes. */
inline Pattern make(Item gear,int piece,const SurvivalAvatar::Profile* profile=nullptr){
    const int kind=SurvivalInventory::Alloy(gear);
    Pattern p{{},{},profile,piece==0?0.f:piece==1?-27.f:27.f,kind==1?20:kind==2?48:32};
    if(DzKit::Sections::visible(gear,piece)){
        if(piece)p.shoulder(kind);else p.torso(kind);
    }
    return p;
}
}
