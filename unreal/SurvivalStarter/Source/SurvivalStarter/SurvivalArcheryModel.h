#pragma once
#include "SurvivalForgeModel.h"

// Local axes in cm. The grip is at the origin, the arrow flies along +X.
namespace DzForge {
constexpr double LimbHeight[]={58,62,68,54,60,56,66,70,59,64};
constexpr double StringDepth[]={18,17,21,15,20,18,19,22,17,20};
inline V nock(int r,double sign){return {-StringDepth[r],0,sign*LimbHeight[r]};}

// Repeated regional crest on the limbs and on the leather case.
inline void crest(Mesh& m,int r,V center,double size){
    const auto p=Sets[r];
    auto point=[&](double y,double z){return center+V{0,y*size,z*size};};
    switch(r){
    case 0:
        for(int j=0;j<5;j++)m.gem(point(4*std::sin(Tau*j/5),4*std::cos(Tau*j/5)),2*size,3.8*size,p.stone,p.edge);
        break;
    case 1:
        for(int j=0;j<3;j++)for(double s:{-1.,1.})m.rod(point(0,7-j*4),point(s*(4+j),1-j*4),2*size,.2*size,p.edge,5);
        break;
    case 2:
        for(int j=0;j<10;j++)m.rod(center,point(8*std::sin(j*Tau/10),8*std::cos(j*Tau/10)),1.6*size,.1*size,p.edge,4);
        break;
    case 3:
        for(double s:{-1.,1.})for(double t:{-1.,1.})m.rod(point(s*5,0),point(0,t*7),1.6*size,1.6*size,p.edge,4);
        break;
    case 4:
        for(int j=-1;j<=1;j++)m.rod(point(0,-7),point(j*5,10-j*j*5),2*size,.2*size,j?p.edge:p.stone,5);
        break;
    case 5:
        for(double s:{-1.,1.})m.gem(point(s*4,2),2.6*size,5*size,p.stone,p.edge);
        break;
    case 6:
        for(int j=0;j<6;j++){
            const double a=j*Tau/6;
            m.rod(center,point(9*std::sin(a),9*std::cos(a)),2*size,.5*size,p.edge,4);
            m.gem(point(6*std::sin(a),6*std::cos(a)),1.5*size,2*size,p.stone,p.edge);
        }break;
    case 7:
        for(int j=-1;j<=1;j++)m.gem(point(4*j,0),2.3*size,(12.-5*j*j)*size,p.base,p.edge);
        break;
    case 8:
        for(double s:{-1.,1.})for(int j=0;j<3;j++)m.rod(point(0,3-4*j),point(8*s,8-5*j),2*size,.05*size,p.edge,5);
        break;
    default:
        for(double s:{-1.,1.}){
            m.rod(point(0,-6),point(6*s,2),3*size,2*size,p.edge,5);
            m.rod(point(6*s,2),point(4*s,10),2*size,.1*size,p.stone,5);
        }
    }
    m.gem(center+V{size,0,0},3*size,(r==5?8:4)*size,p.stone,p.edge);
}
inline Mesh bow(int r,bool strung){
    Mesh m;
    const auto p=Sets[r];
    constexpr double bends[][5]={
        {4,3,-4,-14,-21},{2,-2,-9,-16,-18},{5,6,1,-10,-20},{4,0,-12,-23,-21},{1,4,0,-18,-24},
        {5,2,-9,-16,-24},{-2,2,-2,-15,-24},{6,5,-4,-14,-26},{3,-3,-12,-19,-22},{6,3,-4,-20,-28}};
    m.rod({0,0,-10},{0,0,10},2,2,p.cloth);
    for(double z=-9;z<10;z+=2)m.rod({0,0,z},{0,0,z+.55},2.12,2.12,p.edge);
    for(double s:{-1.,1.}){
        V last{0,0,s*9};
        for(int j=0;j<6;j++){
            const V next=j==5?nock(r,s):V{bends[r][j],0,s*(10+(LimbHeight[r]-10)*(j+1)/6.)};
            const double radius=3.15-.35*j;
            m.rod(last,next,radius,radius-.22,p.base,r==3?4:8);
            for(double t:{-1.,1.})m.rod(last+V{0,t*(radius-.3),0},next+V{0,t*(radius-.6),0},.68,.56,p.edge,6);
            const V joint=(next-last)*.075;
            m.rod(last-joint,last+joint,radius+.28,radius+.28,j%2?p.cloth:p.edge);
            if(j==1 || (j==4 && r>=5))crest(m,r,last+V{-radius,0,0},j==1?.86:.5);
            if(r==1 || r==6 || r==8 || r==9){
                if(j>=1 && j<=4)m.rod(last,next+V{8.+r*.55,0,s*3},2.3,.12,r==6?p.stone:p.edge,5);
            }else if(r==2 || r==5 || r==7){
                m.rod(last+V{3,0,0},next+V{j==5?0.:4.,0,0},1.05,.8,p.stone,5);
            }
            last=next;
        }
        m.gem(last,2,3,p.stone,p.edge);
    }
    if(strung)m.rod(nock(r,-1),nock(r,1),.23,.23,p.stone,5);
    return m;
}
inline Mesh arrow(int r){
    Mesh m;const auto p=Sets[r];
    constexpr double width[]={2.4,2,1.75,3,2.1,2.5,2.7,1.8,3.4,3.2};
    const double w=width[r],base=68.-r%4;
    m.rod({0,0,0},{base,0,0},.55,.65,p.base);
    for(double x:{0.,4.,17.,base-4,base-1})m.rod({x,0,0},{x+1,0,0},.8,.8,p.edge);
    for(int j=0;j<3;j++){
        const double a=Tau*j/3;
        V normal={0,std::cos(a),std::sin(a)};
        V wing=normal*(2.5+.25*(r%5));
        m.quad({3,0,0},{19,0,0},V{12.+r%4,0,0}+wing,V{1.+r%3,0,0}+wing,p.stone);
        m.rod(V{1.+r%3,0,0}+wing,V{12.+r%4,0,0}+wing,.24,.14,p.edge,4);
    }
    m.rod({base-1,0,0},{base+3,0,0},.9,w,p.edge,4);
    m.rod({base+3,0,0},{80,0,0},w,.04,p.stone,4);
    for(double s:{-1.,1.})for(int j=0;j<r%3+1;j++)
        m.rod({base+4+j*2,0,0},{base-1+j*3,0,s*(w+1.-j*.6)},1.25,.04,p.edge,4);
    return m;
}
inline Mesh quiver(int r){
    Mesh m;const auto p=Sets[r];
    const int sides=6+2*(r%4);
    const double top=9.+r%3;
    m.rod({0,0,-29},{0,0,26},7,top,p.base,sides);
    for(double z:{-29.,-23.,13.,23.}){
        const double radius=7.+(top-7.)*(z+29.)/55.;
        m.rod({0,0,z},{0,0,z+3},radius+.6,radius+.8,p.edge,sides);
    }
    m.rod({0,0,26},{0,0,26.4},top-.5,top-.5,p.cloth,sides);
    for(int i=0;i<sides;i+=2){
        const double a=Tau*i/sides;
        m.rod({7*std::cos(a),7*std::sin(a),-27},{top*std::cos(a),top*std::sin(a),24},.75,1,p.cloth,5);
    }
    m.gem({top-.5,0,-3},8,16,p.cloth,p.edge);
    crest(m,r,{top+4,0,-3},1.16);
    for(int j=0;j<5+r%3;j++){
        const double a=Tau*j/(5+r%3);
        const V foot={4*std::cos(a),4*std::sin(a),25};
        const V tip={10*std::cos(a),10*std::sin(a),48.+(j*7+r)%9};
        const auto axis=norm(tip-foot);
        m.rod(foot,tip,.52,.52,p.edge,6);
        for(double s:{-1.,1.}){
            const V vane={0,s*2.7,0};
            m.quad(tip-axis*14,tip-axis*2,tip+vane,tip-axis*9+vane,p.stone);
        }
        m.rod(tip-axis*2,tip,.95,.95,p.base);
    }
    return m;
}
}
