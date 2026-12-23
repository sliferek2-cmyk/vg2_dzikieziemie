#pragma once
#include "SurvivalNight.h"
#include "SurvivalRagdoll.h"

/** Original bone-local shapes for slots 55-64. Only the rig and clips come from the donor. */
namespace DzTen {
using namespace DzRag;
using DzBestiary::Mesh;
constexpr V bone{212,187,144},iron{61,64,76},gold{188,132,62},ink{22,19,29},red{161,39,39};
constexpr V skin[]={{116,94,77},{54,80,109},{89,87,83},{112,62,43},{51,89,85},{80,95,113},
    {86,72,48},{145,49,32},{74,51,98},{96,84,76}};
constexpr V light[]={{179,255,86},{254,76,45},{255,132,41},{255,184,39},{76,237,226},
    {82,200,255},{162,226,64},{255,160,52},{232,138,255},{58,247,175}};
/** Assemble rounded, ridged or tapered pieces in the bind pose. */
struct Maker {
    Mesh& mesh;
    int type;
    const V* b;
    V hide,glow;
    /** Add a smooth closed ellipsoid oriented along its long axis with optional taper. */
    void form(int j,V a,V end,float radius,float width,V col,float taper=0,float flutes=0,bool lit=false){
        constexpr int N=16,H=10;
        const int base=int(mesh.Vertices.size());
        const V axis=unit(end-a),x=unit(cross(std::abs(axis.Z)>.91f?V{0,1,0}:V{0,0,1},axis)),y=cross(axis,x);
        float h=length(end-a)*.5f;
        for(int i=0;i<=H;i++){
            float v=3.14159265f*(float(i)/H-.5f),t=std::sin(v),r=std::max(0.f,std::cos(v)),k=1-t*taper;
            for(int q=0;q<N;q++){
                float u=6.2831853f*q/N,c=std::cos(u),s=std::sin(u);
                float ripple=1+flutes*std::cos(6*u+.8f*t);
                V pos=(a+end)*.5f+axis*(h*t)+(x*(radius*c)+y*(width*s))*(r*k*ripple);
                V normal=unit((x*(c/radius)+y*(s/width))*r+axis*((t*k+r*r*taper)/h));
                V color=col*(lit?1.f:std::clamp((.88f+.13f*t+.055f*std::sin(12*v+3*u))*ripple,.42f,1.15f));
                auto byte=[](float f){return uint8_t(std::clamp(f,0.f,255.f));};
                mesh.Vertices.push_back({{pos.X,pos.Y,pos.Z},{normal.X,normal.Y,normal.Z},
                    {byte(color.X),byte(color.Y),byte(color.Z),uint8_t(lit?255:0)},{uint8_t(j),0,0,0},{1,0,0,0}});
                if(i==H)continue;
                int m=base+i*N+q,n=base+i*N+(q+1)%N;
                if(i>0)mesh.Indices.insert(mesh.Indices.end(),{m,m+N,n});
                if(i<H-1)mesh.Indices.insert(mesh.Indices.end(),{n,m+N,n+N});
            }
        }
    }
    /** Shape a vertical volume or a bioluminescent spot. */
    void bulb(int j,V centre,V size,V col,bool lit=false){
        V z{0,0,size.Z};form(j,centre-z,centre+z,size.X,size.Y,col,0,0,lit);
    }
    /** Taper from the attachment towards the free tip. */
    void spike(int j,V a,V tip,float r,V col){form(j,a-(tip-a)*.13f,tip,r,r,col,.87f,.055f);}
    /** Overlap the pivot ends so flexion does not open a visible seam. */
    void segment(int j,int next,float r,V col){
        V d=unit(b[next]-b[j])*r*.72f;
        form(j,b[j]-d,b[next]+d,r,r*.94f,col,.19f,.095f);
    }
    /** Pelvis, waist, rib cage and an articulated neck. */
    void core(float w){
        bulb(1,b[1],{w*.73f,w*.86f,18},hide);
        form(2,b[1]+V{0,0,-12},b[3]+V{0,0,16},w*.78f,w*.93f,hide,-.18f,.12f);
        bulb(3,b[3],{w,w*1.32f,w*1.15f},hide);
        segment(4,5,12,hide);
        form(3,b[3],b[4]+V{0,0,7},14,15,hide);
        for(float s:{-1.f,1.f})for(int i=0;i<4;i++){
            V c=b[3]+V{w*.58f,0,10.f-7*i};
            form(3,c+V{0,s*w*1.14f,5},c+V{w*.44f,0,-4},3,3,type==9?bone:hide*1.31f);
        }
    }
    /** Three digitigrade sections and a shoulder chain per side. */
    void limb(int j,float s,float w){
        float r=w*.41f;
        segment(j,j+1,r,hide);segment(j+1,j+2,r*.72f,hide);segment(j+2,j+3,r*.56f,iron);
        bulb(j+1,b[j+1],{r*.8f,r*.8f,r*.9f},hide*1.23f);
        bulb(j+3,b[j+3],{13,r,b[j+3].Z},iron);
        for(int i=-1;i<=1;i++)spike(j+3,b[j+3]+V{3,i*4.f,0},b[j+3]+V{20,i*5.f,-3},3,bone);
        const int arm=j+5;
        form(j+4,b[3],b[arm]+V{0,6*s,0},r,r,hide);
        bulb(arm,b[arm],{r*1.35f,r*1.35f,r*1.42f},hide);
        segment(arm,arm+1,r*.84f,hide);segment(arm+1,arm+2,r,hide);
        V hand=b[arm+2];
        bulb(arm+2,hand,{r,r*.83f,12},hide);
        for(int i=-1;i<=1;i++)spike(arm+2,hand+V{4,i*4.f,0},hand+V{15,i*6.f,-24},3.2f,bone);
        if(type==2||type==5){
            bulb(arm+1,b[arm+1]*.45f+hand*.55f,{21,20,25},iron);
            for(int i=-1;i<=1;i++)spike(arm+1,b[arm+1],b[arm+1]+V{i*13.f,s*31,7},6,gold);
        }
        if(type==7){
            form(arm+2,hand,hand+V{42,0,-45},19,14,hide,.44f,.13f);
            spike(arm+2,hand+V{17,0,-12},hand+V{62,0,12},10,red);
            spike(arm+2,hand+V{26,0,-29},hand+V{65,0,-5},11,hide*1.4f);
        }
    }
    /** Construct a readable mask, inset sockets and luminous eyes. */
    void face(V head){
        bulb(5,head,{16,17,19},type==9?bone:hide);
        for(float s:{-1.f,1.f}){
            V eye=head+V{14,s*7,3};
            bulb(5,eye,{5,6,5},ink);
            bulb(5,eye+V{4,0,0},{2,3,2},glow,true);
            spike(5,eye+V{1,0,3},eye+V{0,14*s,12},4,hide*1.44f);
        }
    }
    /** Poison cap with radial gills and smaller colonies on the back. */
    void fungi(V h){
        bulb(5,h+V{0,0,14},{43,47,5},bone);
        form(5,h+V{0,0,14},h+V{0,0,48},38,42,red,.72f,.06f);
        for(int i=0;i<16;i++){
            float a=i*2.4f,r=15+float(i%3)*10;
            bulb(5,h+V{r*std::cos(a),r*std::sin(a),49-.57f*r},{4,4,3},bone);
            V q=b[3]+V{-18,16*std::sin(a),float(i*3-20)};
            bulb(3,q,{10,9,4},red);
        }
    }
    /** Radial mouths and a paired lure. */
    void maw(V h){
        bulb(5,h+V{12,0,-4},{12,22,22},red);
        bulb(5,h+V{17,0,-4},{10,19,19},ink);
        for(int i=0;i<18;i++){
            float a=i*.349066f;V d{0,std::cos(a),std::sin(a)};
            spike(5,h+V{21,0,-4}+d*18,h+V{30,0,-4}+d*9,2.4f,bone);
        }
        for(float s:{-1.f,1.f}){
            V t=h+V{23,s*17,38};
            spike(5,h,t,4,hide);bulb(5,t,{5,5,6},glow,true);
            for(int i=0;i<4;i++)spike(3,b[3],b[3]+V{-40,s*(16+i*8),float(i*19)},7,hide);
        }
    }
    /** Slab shoulders, crenellations and a burning kiln door. */
    void keep(V h){
        V c=b[3];
        form(3,c+V{0,0,-46},c+V{0,0,44},37,48,iron,0,.15f);
        for(float s:{-1.f,1.f})for(int i=0;i<3;i++){
            V q=c+V{float(12-14*i),s*(37+i*5),0};
            form(3,q+V{0,0,-18},q+V{0,0,64.f+i*10},12,13,hide,-.1f,.12f);
            bulb(3,q+V{12,0,33},{2,3,9},glow,true);
        }
        for(int i=-2;i<=2;i++)bulb(3,c+V{39.f-std::abs(i)*2,i*8.f,0},{3,2,16.f-std::abs(i)*3},glow,true);
        bulb(5,h+V{0,0,14},{22,23,9},iron);
    }
    /** Broad boar snout, tusks and a dorsal brush. */
    void boar(V h){
        bulb(5,h+V{16,0,-8},{19,15,11},hide);
        bulb(5,h+V{32,0,-7},{6,12,8},iron);
        for(float s:{-1.f,1.f}){
            bulb(5,h+V{37,s*5,-6},{2,3,3},ink);
            spike(5,h+V{10,s*10,-13},h+V{36,s*29,13},6,bone);
            spike(5,h,h+V{-10,s*31,24},10,hide);
            for(int i=0;i<10;i++)spike(3,b[3]+V{0,0,float(i*5-19)},b[3]+V{-55,s*15,float(i*7+6)},8,ink);
        }
    }
    /** Flared brass bell, clapper and suspension ring. */
    void bell(V h){
        form(5,h+V{0,0,-15},h+V{0,0,36},21,23,gold,.46f,.1f);
        bulb(5,h+V{0,0,-6},{31,31,5},gold);
        bulb(5,h+V{20,0,-17},{7,7,9},glow,true);
        for(int i=0;i<20;i++){
            float a=i*.3141593f;bulb(5,h+V{0,11*std::cos(a),40+11*std::sin(a)},{3,3,3},gold);
        }
        for(float s:{-1.f,1.f})for(int i=0;i<6;i++)spike(1,b[1]+V{0,s*13,0},b[1]+V{float(12-8*i),s*(23+i*2),float(-45-i*6)},7,hide);
    }
    /** Wide hammer crest with terminal eyes and swept dorsal fin. */
    void hammer(V h){
        form(5,h+V{0,-58,6},h+V{0,58,6},15,13,hide);
        for(float s:{-1.f,1.f}){
            V t=h+V{0,47*s,6};
            bulb(5,t,{14,13,14},iron);bulb(5,t+V{12,0,0},{5,6,6},glow,true);
        }
        for(int i=0;i<8;i++)spike(3,b[3]+V{0,0,float(i*6-18)},b[3]+V{-67,0,float(11*i-8)},12,hide);
    }
    /** Forked willow crown and hanging moss. */
    void willow(V h){
        for(float s:{-1.f,1.f})for(int i=0;i<4;i++){
            V q=h+V{float(-24+i*10),s*(25+11*i),float(61-10*i)};
            spike(5,h,q,8,hide);spike(5,q*.6f+h*.4f,q+V{-9,0,19},4,hide);
            for(int k=0;k<4;k++)spike(5,q,q+V{float(k*4-7),s*k*4,float(-29-9*k)},3,{88,116,55});
            spike(5,h+V{13,s*i*3,-6},h+V{19,s*i*4,float(-46+i*5)},4,hide);
        }
    }
    /** Layered shell with long eye stalks. */
    void shell(V h){
        for(int i=0;i<5;i++)bulb(3,b[3]+V{-14,0,float(i*9-11)},{27,34.f+i*4,14},hide*(.74f+i*.12f));
        for(float s:{-1.f,1.f}){
            V t=h+V{11,s*22,29};spike(5,h,t,6,hide);bulb(5,t,{6,6,6},ink);
            bulb(5,t+V{5,0,0},{3,4,4},glow,true);
        }
    }
    /** Four layered moth wings with concentric ocelli. */
    void wings(V h){
        for(float s:{-1.f,1.f}){
            spike(5,h,h+V{3,s*27,45},4,ink);
            for(int sign:{-1,1}){
                V q=b[3]+V{-23,0,0},d{-19,s*(sign>0?105.f:76.f),sign*78.f};
                for(int i=0;i<6;i++)form(3,q,q+d+V{0,-s*i*6,float(-i*sign*8)},10,20,hide*(1.55f-i*.12f),-.44f,.055f);
                V c=q+d*.65f;
                bulb(3,c+V{12,0,0},{5,14,16},gold);bulb(3,c+V{15,0,0},{4,11,13},ink);
                bulb(3,c+V{19,0,0},{2,6,8},glow,true);
            }
        }
    }
    /** Ossuary with a segmented aureole and an exposed soul behind ribs. */
    void shrine(V h){
        for(int i=0;i<32;i++){
            float a=i*.19634954f;V dir{0,std::sin(a),std::cos(a)},q=h+V{-34,0,0};
            bulb(3,q+dir*56,{4,6,6},gold);
            if(i%2==0)spike(3,q+dir*54,q+dir*79,4,bone);
        }
        bulb(3,b[3]+V{27,0,0},{11,15,21},glow,true);
        for(float s:{-1.f,1.f})for(int i=0;i<5;i++){
            V q=b[3]+V{0,0,float(i*10-20)};
            spike(3,q+V{0,s*33,3},q+V{46,0,-6},5,bone);
        }
    }
    /** Dispatch a separate silhouette per entry. */
    void construct(int first){
        constexpr float width[]={16,18,33,26,17,31,15,21,14,27};
        float w=width[type];core(w);
        limb(first,-1,w);limb(first+18,1,w);
        V h=b[5];face(h);
        switch(type){
        case 0:fungi(h);break;case 1:maw(h);break;case 2:keep(h);break;case 3:boar(h);break;
        case 4:bell(h);break;case 5:hammer(h);break;case 6:willow(h);break;case 7:shell(h);break;
        case 8:wings(h);break;case 9:shrine(h);break;
        }
    }
};
/** Replace the complete surface once on spawn, leaving animation keys untouched. */
inline bool build(Mesh& mesh,int id){
    if(id<54 || id>=64)return false;
    int type=id-54,rig=int(DzNight::rig(id));
    if(rig<1 || mesh.Bones!=(rig==3?43u:49u))return false;
    mesh.Vertices.clear();mesh.Indices.clear();
    Maker{mesh,type,Bind[rig-1],skin[type],light[type]}.construct(rig==1?9:7);
    return mesh.Valid();
}
}
