#pragma once
#include "SurvivalCombatModel.h"
#include "SurvivalBestiary.h"
#include <algorithm>
#include <cmath>

namespace DzWound {
enum class Zone { Body, Head, LeftLeg, RightLeg, Arm };
struct State {
    float leg=0,arm=0;
    int side=-1;
    void tick(float dt){
        leg=std::max(0.f,leg-dt);
        arm=std::max(0.f,arm-dt);
        if(leg==0)side=-1;
    }
    void apply(Zone zone){
        if(zone==Zone::LeftLeg || zone==Zone::RightLeg){
            leg=6.f;side=zone==Zone::LeftLeg?0:1;
        }
        if(zone==Zone::Arm)arm=5.f;
    }
    float pace() const {return leg>0?.6f:1.f;}
    int outgoing(int loss) const {return arm>0 && loss>0?std::max(1,int(std::round(.75f*loss))):loss;}
};
inline float impact(float base,Zone zone){return zone==Zone::Head?base*1.75f:base;}
// Joint numbering follows the four shipped DZB rigs. The spider has two
// pedipalps in front of four pairs of legs. Horn tips never count as a face by height.
inline Zone joint(DzCombat::Species form,int j){
    if(form==DzCombat::Species::Spider){
        if(j==2)return Zone::Head;
        if(j>=8 && j<20)return Zone::LeftLeg;
        if(j>=23 && j<35)return Zone::RightLeg;
        if((j>=5 && j<8)||(j>=20 && j<23))return Zone::Arm;
        return Zone::Body;
    }
    const int first=form==DzCombat::Species::Hound?9:7;
    if(j>=4 && j<first)return Zone::Head;
    for(int s=0;s<2;s++){
        const int offset=j-first-18*s;
        if(offset>=0 && offset<4)return s==0?Zone::LeftLeg:Zone::RightLeg;
        if(offset>=5 && offset<18)return Zone::Arm;
    }
    return Zone::Body;
}
// Blend skin influence at the intersection instead of using a fixed world height.
inline Zone skin(DzCombat::Species form,const DzBestiary::Vertex& a,const DzBestiary::Vertex& b,
                 const DzBestiary::Vertex& c,double u,double v){
    double weights[5]={};
    auto add=[&](const DzBestiary::Vertex& vertex,double weight){
        for(int i=0;i<4;i++)weights[int(joint(form,vertex.Joint[i]))]+=vertex.Weight[i]*weight;
    };
    add(a,1-u-v);add(b,u);add(c,v);
    return Zone(std::max_element(weights,weights+5)-weights);
}
}
