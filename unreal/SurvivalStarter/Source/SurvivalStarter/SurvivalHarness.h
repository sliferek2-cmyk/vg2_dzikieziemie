#pragma once
#include "SurvivalForgeModel.h"
#include "SurvivalInventoryModel.h"
#include <array>

namespace DzHarness {
using DzForge::V;
using DzForge::Mesh;
using DzForge::Dye;
using DzForge::Tau;
using SurvivalInventory::Item;
constexpr DzForge::Palette colours[]={
    {0x39725c,0xcba365,0xb0f2c4,0x184238},
    {0x47647e,0xe1b76e,0x7ed7e4,0x203045},
    {0x515362,0xf2c36d,0xff7150,0x791e2d}
};
// Parts use the avatar's 175 cm reference space. Paired cuffs use a wrist-local axis.
inline Mesh make(int kind,int slot){
    Mesh m;
    const auto p=colours[kind];
    const int n=16;
    auto band=[&](V a,V b,double x,double y,double X,double Y,Dye shade,double scallop=0.){
        auto at=[&](int i,bool top){
            const double t=Tau*i/n;
            return (top?b:a)+V{std::cos(t)*(top?X:x),std::sin(t)*(top?Y:y),top?0.:-scallop*(i%2)};
        };
        for(int i=0;i<n;++i)m.quad(at(i,false),at(i+1,false),at(i+1,true),at(i,true),shade);
    };
    if(slot==0){
        // Open hood, ridged nasal helm and closed cheek guards.
        const double r=12.5+kind*.45;
        band({5,0,166},{4,0,174},r+1,r,11,9,p.base);
        band({4,0,174},{3,0,179.+kind},11,9,.2,.2,p.base);
        band({5,0,165},{5,0,167},r+1.6,r+.6,r+1.4,r+.4,p.edge);
        for(double s:{-1.,1.}){
            m.quad({-9,0,166},{4,s*r,166},{4,s*(r+1),148},{-11,0,144},kind?p.base:p.cloth);
            m.quad({4,s*r,166},{14,s*10,166},{12,s*11,151},{4,s*(r+1),148},p.base);
            m.rod({12,s*11,151},{14,s*10,166},.6,.6,p.edge);
            if(kind==2)m.rod({0,s*12,166},{-9,s*18,180},2.4,.25,p.edge);
        }
        m.gem({19.5,0,167},2.3,3,p.stone,p.edge);
        if(kind)m.rod({19,0,166},{20,0,156},1.6,1,p.edge);
        if(kind==2){
            for(double s:{-1.,1.})m.quad({20,0,148},{20,0,158},{14,s*11,158},{12,s*11,148},p.base);
            for(double z:{151.,154.,157.})for(double s:{-1.,1.})m.rod({20.4,0,z},{14.5,s*10,z},.5,.5,p.edge);
        }
    }else if(slot==1){
        band({3,0,89},{3,0,133},17,20,20,24,p.cloth);
        const int rows=kind==1?7:kind==2?4:2;
        for(int i=0;i<rows;++i){
            const double f=double(i)/rows,z=97+37*f,h=37./rows;
            band({3,0,z},{3,0,z+h+1},18+5*f,21+5*f,18+5*f,21+5*f,p.base,kind==1?3.:1.);
            band({3,0,z-.5},{3,0,z+1},18.4+5*f,21.4+5*f,18.3+5*f,21.3+5*f,p.edge,kind==1?3.:1.);
        }
        band({3,0,134},{3,0,144},23,26,13,16,p.base);
        band({3,0,143},{3,0,147},14,17,13,15,p.edge);
        band({3,0,91},{3,0,99},19,22,18,21,0x462e23);
        band({3,0,74},{3,0,94},20,26,18,22,p.cloth,3);
        band({3,0,73},{3,0,75},20.4,26.4,20.2,26.2,p.edge,3);
        m.gem({23,0,95},5,4,p.edge,p.base);
        for(double s:{-1.,1.}){
            m.rod({26,0,119},{19,s*16,136},1,1.2,p.edge);
            for(int i=0;i<kind;++i){
                const double z=143-i*6;
                band({3,23*s,z-6},{3,21*s,z+4},13,10+kind*2,9,7,p.base,2);
                band({3,23*s,z-7},{3,23*s,z-5},13.4,10.5+kind*2,13,10.+kind*2,p.edge,2);
            }
        }
        m.gem({26,0,123},4+kind,7+kind,p.stone,p.edge);
    }else if(slot==5){
        // Vertical pleats and a woven double border, anchored across the shoulders.
        constexpr int cols=16,rows=22;
        auto at=[&](int i,int j){
            const double u=2.*i/cols-1,v=double(j)/rows;
            return V{-15-10*v-3*std::sin(v*3.14)+2*std::cos(5*Tau*i/cols)*v,
                u*(19+10*v),140-(64+12*kind)*v+u*u*7*v};
        };
        for(int j=0;j<rows;j++)for(int i=0;i<cols;i++){
            const double mid=std::abs(i-7.5);
            const bool crest=std::abs(mid+std::abs(j-9)*.5-3)<.52;
            m.quad(at(i,j),at(i+1,j),at(i+1,j+1),at(i,j+1),
                (i==0 || i==15 || j==20 || crest)?p.edge:(j==21 || mid<1?p.base:p.cloth));
        }
    }else for(double s:{-1.,1.}){
        const double y=(slot==2?14.5:slot==3?17.:10.)*s;
        if(slot==2){
            band({5,y,48},{3,y,85},11,9,15,11,p.cloth);
            for(int i=0;i<=kind;++i){
                const double z=80-9*i;
                band({5,y,z-6},{4,y,z+5},15.-i,11,14.-i,11,p.base,3);
                band({5,y,z-7},{5,y,z-5},15.5-i,11.4,15.-i,11,p.edge,3);
            }
            m.gem({15,y,48},7,8,p.base,p.edge);
        }else if(slot==3){
            band({4,y,8},{3,y,42},10,8,12,10,p.base);
            for(int i=0;i<=kind;++i)band({3,y,37.-i*8},{3,y,39.-i*8},12,10.3,12,10.3,p.edge);
            band({10,y,.6},{10,y,10},20,9,19,8.8,p.cloth);
            band({10,y,.5},{10,y,2.2},20.4,9.4,20.4,9.4,p.edge);
            m.rod({8,y,8},{27,y,6.6},8,6.2,p.base,12);
            m.rod({25,y,6.6},{30,y,6.},6.6,4.2,p.edge,12);
        }else if(slot==4){
            band({0,y,-4},{0,y,18},5,5,7,7,p.base);
            for(int i=0;i<=kind+1;++i)band({0,y,16.-i*6},{0,y,18.-i*6},7.3-i*.5,7.3-i*.5,7.3-i*.5,7.3-i*.5,p.edge);
            m.rod({0,y,-2},{0,y,-9},5.6,4.2,p.cloth);
        }
    }
    return m;
}
inline const Mesh& model(int k,int p){
    static const auto meshes=[](){
        std::array<Mesh,18> all;
        for(int i=0;i<18;i++)all[i]=make(i/6,i%6);
        return all;
    }();
    return meshes[6*k+p];
}
inline V drape(V q,int k,double time,double wind,double speed,double wet,double snow,double lateral){
    const double t=std::clamp((140-q.z)/(64+12*k),0.,1.);
    const double power=(1-.19*k)*(1-.32*wet-.23*snow);
    const double ripple=std::sin(time*5.2-6*t+q.y*.06)+.32*std::sin(time*8.4-11*t);
    const double drag=t*t*power*(speed*37+wind*(17+5*ripple)+3+2*ripple);
    q.x-=drag;
    q.y+=t*t*power*(wind*(13+5*ripple)-lateral*18);
    q.z+=drag*.38;
    return q;
}
}
