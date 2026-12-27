#pragma once
#include "SurvivalHarness.h"
#include "SurvivalWrist.h"

namespace DzHands {
using DzHarness::Mesh;
using DzHarness::Vertex;
using DzForge::V;
using DzForge::Dye;
// In grip space Z runs along the handle and +Y is the back of the hand.
// Keep the same rings through flexion so UE can update the section in place.
inline void finger(Mesh& m,const V (&p)[5],double radius,Dye skin,Dye cap,Dye seam,bool glove){
    constexpr int steps=4;
    auto sample=[&](double u,double v,double lift){
        const double t=v*4;
        const int i=std::min(3,int(t));
        const double f=t-i;
        const V axis=p[i+1]-p[i];
        const V a=i?DzForge::norm(p[i+1]-p[i-1]):DzForge::norm(axis);
        const V b=i<3?DzForge::norm(p[i+2]-p[i]):DzForge::norm(axis);
        const V tangent=DzForge::norm(a*(1-f)+b*f);
        const V back=DzForge::norm(DzForge::cross({0,0,1},tangent));
        const V across=DzForge::cross(tangent,back);
        const V centre=p[i]+axis*f+((a*DzForge::length(axis)-axis)*(1-f)+(axis-b*DzForge::length(axis))*f)*(f*(1-f));
        const double r=radius*(1.-.19*v+.055*std::sin(f*3.14159))*(i==3?std::sqrt(1.-.999*f*f):1.);
        const double angle=u*DzForge::Tau;
        return centre+(back*std::cos(angle)+across*std::sin(angle))*(r+lift);
    };
    m.grid(10,4*steps,true,[&](double u,double v){return Vertex{sample(u,v,0),skin};});
    for(int k=glove?0:2;k<3;++k){
        m.grid(6,4,false,[&](double u,double v){
            const double width=(glove?.31:.24)*(.83+.17*std::sin(v*3.14159));
            return Vertex{sample((u-.5)*width,(k+.07+.88*v)*.25,glove?.116:.037),
                glove && v==0?seam:cap};
        });
    }
}
inline void build(Mesh& m,double curl,int tier,Dye skin,const DzForge::Palette& finish,const DzWrist::Pose& pose={}){
    const bool glove=tier>=0;
    const Dye base=glove?finish.cloth:skin;
    const Dye cap=glove?finish.base:((skin&0xfefefe)>>1)+0x7f7069;
    const double extra=glove?.09:0.;
    // Continuous heel, metacarpals and knuckle line. The palm arches
    // around the shaft while its base blends into the forearm.
    m.grid(20,21,true,[&](double u,double v){
        const auto ease=[](double t){
            t=std::max(0.,std::min(1.,t));
            return t*t*(3.-2.*t);
        };
        const double x=-10.+11.1*v;
        const double knuckle=ease((x+7.)/6.);
        const double arch=ease((x+6.6)/5.5);
        const double end=std::sqrt(1.-.999*std::pow(ease((x-.1)),2));
        const double heel=.58+.42*ease(v*7.);
        const double a=DzForge::Tau*u;
        const double z=(2.7+1.68*knuckle+extra)*std::sin(a)*end*heel;
        const double pad=.08*std::cos((z-1.12)*DzForge::Tau/2.24)*knuckle;
        const double y=2.76*curl*arch+(2.12-.91*arch+extra+pad)*std::cos(a)*end*heel;
        return Vertex{{x,y,z},base};
    });
    if(glove)m.oval({-2.,2.52*curl+1.01,0},{3.18,.74,4.08},cap);
    const double lengths[]={7.6,8.35,7.88,6.45};
    for(int j=0;j<4;++j){
        const double z=3.36-2.24*j,h=lengths[j];
        const double drift=(1.5-j)*.46, bend=.55+.19*j;
        V p[]={{.06,0,z},{.41*h,-.16,z+drift*.38},{.73*h,-bend,z+drift*.75},
               {.92*h,-bend*1.86,z+drift},{h,-bend*2.35,z+drift}};
        const V wrap[]={{.02,2.72,z},{2.54,1.54,z},{2.59,-1.23,z},
                        {.62,-2.62,z},{j==3?-.46:-1.04,-2.54,z}};
        // Open the distal joints first. Keep the knuckles on the handle.
        for(int i=0;i<5;++i){
            const double flex=curl*(1.-(1.-pose.finger(j))*i*.25);
            p[i]=p[i]+(wrap[i]-p[i])*flex;
        }
        if(pose.stringHand){
            // Split finger draw. Leave a channel for the nock between index and middle.
            const double level=z-1.82+(j==0?.48:0.);
            const double close=j==3?.56-.17*pose.open:pose.hook;
            const V hook[]={{-.42,2.52,level},{1.45,1.58,level},{1.32,-.57,level},
                            {-.18,-1.62,level},{-1.32,-1.63,level}};
            const V loose[]={{-.42,2.52,level},{2.54,2.19,level+drift*.3},
                {.67*h,1.78,level+drift*.6},{.85*h,1.26,level+drift},{.94*h,1.04,level+drift}};
            for(int i=0;i<5;++i){
                p[i]=loose[i]+(hook[i]-loose[i])*close;
                p[i].y+=pose.open*i*.35;
                p[i].z+=(z-level)*(i==0?1.:i==1?.34:0.);
                // The narrow arrow is pinched closer to the palm than a sword.
                const V pinch{wrap[i].x*.76,wrap[i].y*(i==0?1.:.65),z};
                p[i]=p[i]+(pinch-p[i])*pose.shaftGrip;
            }
        }
        finger(m,p,(j==3?.83:.96)+extra,base,cap,finish.edge,glove);
    }
    V thumb[]={{-4.7,0,2.46},{-3.1,-1.23,4.03},{-.86,-1.88,5.17},{1.19,-2.4,5.72},{2.15,-2.68,5.7}};
    const V oppose[]={{-4.9,.26,2.61},{-3.4,-2.28,4.01},{-1.36,-3.84,4.22},{.72,-4.23,3.18},{1.52,-4.06,2.31}};
    for(int i=0;i<5;++i)thumb[i]=thumb[i]+(oppose[i]-thumb[i])*curl*(.86+.14*pose.pressure);
    if(pose.stringHand){
        const V tucked[]={{-5.,.66,2.1},{-4.1,.16,3.8},{-2.9,-.35,4.32},{-1.83,-.32,3.94},{-1.38,-.22,3.25}};
        for(int i=0;i<5;++i)thumb[i]=tucked[i]+V{0.,0.,.22*i*pose.open}+(oppose[i]-tucked[i])*pose.shaftGrip;
    }
    finger(m,thumb,1.18+extra,base,cap,finish.edge,glove);
}
}
