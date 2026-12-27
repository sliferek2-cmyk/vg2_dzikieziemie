#pragma once
#include <vector>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include "SurvivalAvatarModel.h"

// Model space in cm. +X faces the camera, +Z runs from the grip to the tip.
namespace DzForge {
struct V {
    double x,y,z;
    V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
    V operator*(double s)const{return {x*s,y*s,z*s};}
};
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline double length(V v){return std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z);}
inline V norm(V v){return v*(1./length(v));}
using Dye=std::uint32_t;
struct Palette {Dye base,edge,stone,cloth;};
constexpr Palette Sets[]={
 {0x397352,0xf5d58a,0xffedb5,0x1e433b},{0x244739,0xb88945,0x9be580,0x4d3021},
 {0xa65e17,0xffdf7c,0xff941f,0x4c2632},{0x984029,0xf8a653,0x64e4ca,0x352630},
 {0x245357,0x84bda0,0xb8ff47,0x232e39},{0x7d1733,0xffbc79,0xff345b,0x381a37},
 {0x4072a7,0xf0faff,0x65edff,0x162f52},{0x163984,0x68d8ff,0xe2ffff,0x161b4c},
 {0x542a78,0xc499f4,0xff4caa,0x251d39},{0x343340,0xff762c,0xffdc57,0x211920}};
struct Face {V a,b,c;Dye color;};
constexpr double Tau=6.283185307179586;
struct Mesh {
    std::vector<Face> faces;
    void tri(V a,V b,V c,Dye color){
        if(length(cross(b-a,c-a))>.00001)faces.push_back({a,b,c,color});
    }
    void quad(V a,V b,V c,V d,Dye color){tri(a,b,c,color);tri(a,c,d,color);}
    // Capped, tapered rod with a local orthogonal basis.
    void rod(V a,V b,double r,double t,Dye color,int sides=8){
        V z=norm(b-a),u=norm(cross(z,std::abs(z.x)<.85?V{1,0,0}:V{0,1,0})),v=cross(z,u);
        auto arc=[&](int i){return u*std::cos(Tau*i/sides)+v*std::sin(Tau*i/sides);};
        for(int i=0;i<sides;i++){
            V j=arc(i),k=arc(i+1);
            quad(a+j*r,a+k*r,b+k*t,b+j*t,color);
            tri(a,a+k*r,a+j*r,color);tri(b,b+j*t,b+k*t,color);
        }
    }
    // Raised central ridge and independently bevelled perimeter on both sides.
    void plate(V hub,std::initializer_list<V> rim,double thick,Dye color,Dye edge){
        V last=*(rim.end()-1);
        for(V p:rim){
            for(double s:{-1.,1.}){
                V lift={s*thick,0,0},l=last*.85+hub*.15+lift*.36,r=p*.85+hub*.15+lift*.36;
                if(s>0){quad(last,p,r,l,edge);tri(l,r,hub+lift,color);}
                else {quad(p,last,l,r,edge);tri(r,l,hub+lift,color);}
            }
            last=p;
        }
    }
    void gem(V c,double w,double h,Dye color,Dye edge){
        plate(c,{c+V{0,0,-h},c+V{0,w,0},c+V{0,0,h},c+V{0,-w,0}},w*.64,color,edge);
    }
};
inline Mesh weapon(int r){
    Mesh m;const auto p=Sets[r];
    constexpr double shafts[]={12,39,69,38,27,13,44,63,38,17};
    double h=shafts[r],bottom=r==2||r==7?-45.:-16.;
    m.rod({0,0,bottom},{0,0,h},1.7,1.9,p.cloth);
    for(double z=bottom+2;z<h;z+=5)m.rod({0,0,z},{0,0,z+1},2.,2.,p.base);
    for(double z:{bottom,-9.,8.,h-2})m.rod({0,0,z},{0,0,z+2},2.45,2.25,p.edge);
    m.gem({0,0,bottom},3,5,p.stone,p.edge);
    auto blade=[&](double y,double z,double w,double tip,double bend){
        m.plate({0,y,z+(tip-z)*.37},{{0,y,z-4},{0,y+w,z+3},{0,y+w*.70+bend*.5,(z+tip)*.5},{0,y+bend,tip},
            {0,y-w*.70+bend*.5,(z+tip)*.5},{0,y-w,z+3}},2.7,p.base,p.edge);
        m.rod({2.8,y,z+1},{1,y+bend*.7,z+(tip-z)*.7},.7,.12,p.stone,5);
    };
    if(r==0){
        blade(0,h,6,56,0);
        for(double s:{-1.,1.})m.gem({0,8*s,h+3},5,8,p.base,p.edge);
    }else if(r==1 || r==6){
        for(double s:{-1.,1.}){
            if(r==1 && s>0){m.rod({0,0,h},{0,13,h+4},4,.2,p.edge);continue;}
            const double a=r==1?1.:1.19;
            m.plate({0,s*11,h},{{0,s*2,h-4},{0,s*17*a,h-14},{0,s*21*a,h-3},{0,s*20*a,h+9},{0,s*15*a,h+15},{0,s*3,h+5}},3,p.base,p.edge);
            m.gem({3,s*12,h+1},3,6,p.stone,p.edge);
        }
        m.rod({0,0,h-5},{0,0,h+8},4,3,p.edge);
        if(r==6)m.gem({0,0,h+10},4,11,p.stone,p.base);
    }else if(r==2 || r==7){
        blade(0,h,5,h+35,0);
        for(double s:{-1.,1.}){
            m.rod({0,0,h-5},{0,s*11,h+5},2.8,1.5,p.edge);
            if(r==7)blade(s*11,h+6,3,h+29,s*3);
            else m.gem({0,s*9,h+5},3.8,9,p.stone,p.edge);
        }
    }else if(r==3){
        m.rod({0,-15,h},{0,15,h},9,9,p.base,8);
        for(double s:{-1.,1.}){
            m.rod({0,s*11,h},{0,s*16,h},10,10,p.edge);
            m.rod({0,s*16,h},{0,s*18,h},9,7,p.cloth);
        }
        m.gem({9,0,h},6,7,p.stone,p.edge);
    }else if(r==4){
        V last{0,0,h-2};
        for(int i=1;i<=13;i++){
            double a=3.65*i/13;
            V next{0,14*(std::cos(a)-1),h+17*std::sin(a)};
            m.rod(last,next,5.-(i-1)*.36,5.-i*.36,p.base,6);
            m.rod(last+V{0,0,2},next+V{0,0,2},1.2,.9,p.edge);
            last=next;
        }
    }else if(r==5){
        blade(0,h,2.7,85,0);
        m.rod({0,-13,h},{0,13,h},1.4,1.4,p.edge);
        for(int i=0;i<12;i++){
            auto arc=[&](double a){return V{0,11*std::sin(a),h-11+11*std::cos(a)};};
            m.rod(arc(Tau*i/24),arc(Tau*(i+1)/24),1.25,1.25,p.edge);
        }
    }else if(r==8){
        m.rod({0,0,h-8},{0,0,h+8},10,9,p.base,10);
        for(int k=0;k<8;k++){
            double a=Tau*k/8;
            m.rod({0,0,h},{0,20*std::cos(a),h+20*std::sin(a)},5,.2,p.edge,5);
        }
        m.gem({11,0,h},7,9,p.stone,p.cloth);
    }else{
        blade(0,h,9,92,-4);
        for(double s:{-1.,1.}){
            m.rod({0,0,h},{0,s*19,h+8},4,.65,p.edge);
            for(int j=0;j<4;j++)m.rod({0,s*5,h+8+j*10},{0,s*(12.-j),h+19+j*10},3.1,.1,p.base,4);
        }
    }
    m.gem({4,0,h},3.4,5,p.stone,p.edge);
    return m;
}
inline Mesh armour(int r,const SurvivalAvatar::Profile& style){
    Mesh m;
    const auto p=Sets[r];
    const int n=16+4*(r%3);
    auto band=[&](double z,double h,double x,double y,double X,double Y,Dye color,double scallop=0.){
        auto ring=[&](int i,bool top){
            const double a=Tau*i/n;
            return V{3+(top?X:x)*std::cos(a),(top?Y:y)*std::sin(a),top?h:z-scallop*(i%2)};
        };
        for(int i=0;i<n;++i)m.quad(ring(i,false),ring(i+1,false),ring(i+1,true),ring(i,true),color);
    };
    band(82,137,16,22,18,23,p.cloth);
    band(86,99,19,25,17,20,p.base,3+r%4*2);
    for(int i=0;i<3;i++){
        double z=99.+i*5;
        band(z, z+6,18+i,21+i,17+i,20+i,p.base,2);
        band(z-.5,z+1,18.3+i,21.3+i,18.3+i,21.3+i,p.edge,2);
    }
    band(95,102,19,22,19,22,p.cloth);
    band(96,97,19.4,22.4,19.4,22.4,p.edge);
    m.gem({23,0,99},5,4,p.edge,p.base);
    band(114,134,19,23,21,25,p.base,5);
    band(134,144,21,25,14,18,p.base);
    band(141,145,17,21,12,16,p.edge);
    band(144,148,13,17,11,14,p.cloth);
    for(double s:{-1.,1.}){
        m.rod({24,0,120},{19,s*15,134},1.7,1,p.edge);
        m.rod({24,0,115},{18,s*15,126},.8,.5,p.edge);
        const double y=s*(26+r%3);
        V cap={2,y,141};
        for(int i=0;i<=r%3;i++){
            V center=cap-V{0,0,i*5.};
            double d=11.+r%4-i;
            m.rod(center-V{0,0,9},center,d,d*.68,p.base,r==3?4:8);
            m.rod(center-V{0,0,10},center-V{0,0,8},d+.3,d+.3,p.edge,r==3?4:8);
        }
        m.gem({15,y,136},3,4,p.stone,p.edge);
        switch(r){
        case 0:
            for(int j=-2;j<=2;j++)m.gem({6,y+j*4.,143.-j*j},3,6,p.stone,p.edge);
            break;
        case 1:
            m.rod(cap,cap+V{-4,s*12,14},4,.3,p.edge);
            m.rod(cap+V{-2,s*5,6},cap+V{2,s*4,15},2,.1,p.stone);break;
        case 2:
            m.rod({12,y,140},{17,y,140},8,6,p.edge,12);
            for(int j=-2;j<=2;j++)m.rod(cap,cap+V{0,j*7.,17.-j*j*2},3,0,p.edge,4);
            break;
        case 3:
            for(int j=-1;j<=1;j++)m.rod({j*7.,y,139},{j*7.,y+s*6,147},5,5,j?p.edge:p.base,4);
            break;
        case 4:
            for(int j=0;j<5;j++)m.rod(cap+V{j*4.-8,0,0},cap+V{j*4.-11,s*(17-j*2.),18.-j*3},3,.15,j%2?p.edge:p.base,5);
            break;
        case 5:
            for(int j=-1;j<=1;j++)m.gem(cap+V{4,y*.18+j*6,3},5,14.-j*j*6,p.stone,p.edge);
            break;
        case 6:
            for(int j=-1;j<=1;j++)m.rod(cap+V{j*7.,0,-5},cap+V{j*9.,s*(21.-j*j*10),14.-j*4},6,.1,j?p.stone:p.edge,5);
            break;
        case 7:
            for(int j=0;j<3;j++)m.rod(cap+V{0,s*j*5,-6},cap+V{-4,s*(3+j*8.),29.-j*7},5,.1,j%2?p.stone:p.edge,4);
            break;
        case 8:
            for(int j=0;j<7;j++){
                double a=Tau*j/7;
                m.rod(cap+V{0,0,-4},cap+V{19*std::cos(a),s*17*std::sin(a),10.+j},4,.1,j%2?p.edge:p.base);
            }break;
        case 9:
            m.rod(cap-V{0,0,6},cap+V{0,s*15,8},11,6,p.base);
            m.rod(cap+V{0,s*15,8},cap+V{-4,s*12,26},6,.1,p.edge);
            for(int j=0;j<3;j++)m.gem({15,y+s*(j*5.-3),133.-3*j},2,9,p.stone,p.edge);
            break;
        }
    }
    m.gem({25,0,128},8,13,p.cloth,p.edge);
    m.gem({29,0,129},5,8,p.stone,p.edge);
    const double unit=(style.Value[SurvivalAvatar::Body]?174.813:160.542)/175.;
    for(auto& f:m.faces)for(auto* point:{&f.a,&f.b,&f.c}){
        auto q=SurvivalAvatar::Fit(style,point->y*unit,point->x*unit,point->z*unit);
        *point={q.X,q.Y,q.Z};
    }
    return m;
}
}
