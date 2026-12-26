#pragma once
#include "SurvivalNight.h"
#include "SurvivalRagdoll.h"
#include "SurvivalTen.h"

/** Construct bone-weighted appendages directly in DZB bind space. */
namespace DzNight {
using DzRag::V;
using DzRag::operator+;
using DzRag::operator-;
using DzRag::operator*;
using DzRag::unit;
using DzRag::cross;
using DzRag::dot;
using DzBestiary::Mesh;
constexpr V Tints[]={{146,197,87},{207,59,46},{157,157,179},{240,107,39},{94,211,247},
    {233,186,114},{105,161,117},{214,221,186},{152,98,220},{255,203,77}};
/** Clamp linear colour channels to the stored 8-bit palette. */
inline uint8_t channel(float v){return uint8_t(std::clamp(v,0.f,255.f));}
struct Sculpt {
    Mesh& mesh;
    V tint;
    /** Add one weighted, flat-shaded facet. Reverse UE winding relative to outward normals. */
    void face(int joint,V a,V b,V c,V colour){
        V n=unit(cross(b-a,c-a));
        if(dot(n,n)<.5f)return;
        for(V p:{a,c,b}){
            DzBestiary::Vertex v{{p.X,p.Y,p.Z},{n.X,n.Y,n.Z},
                {channel(colour.X),channel(colour.Y),channel(colour.Z),0},{uint8_t(joint),0,0,0},{1,0,0,0}};
            mesh.Indices.push_back(int(mesh.Vertices.size()));
            mesh.Vertices.push_back(v);
        }
    }
    /** Tapered closed shaft with two independent radii. */
    void shaft(int joint,V a,V b,float r,float end,V colour){
        const V z=unit(b-a),x=unit(cross(z,std::abs(z.Z)<.9f?V{0,0,1}:V{0,1,0})),y=cross(z,x);
        V last=x;
        for(int i=1;i<=8;++i){
            const float angle=i*.7853981634f;
            V next=x*std::cos(angle)+y*std::sin(angle);
            V u=a+last*r,v=a+next*r,w=b+next*end,t=b+last*end;
            face(joint,u,v,w,colour);face(joint,u,w,t,colour);
            face(joint,a,v,u,colour);face(joint,b,t,w,colour);
            last=next;
        }
    }
    /** Curved horn, claw, fang or blade. */
    void horn(int joint,V a,V elbow,V tip,float r){
        V prev=a;
        for(int j=1;j<=6;++j){
            const float t=j/6.f,u=1-t;
            const V q=a*(u*u)+elbow*(2*t*u)+tip*(t*t);
            shaft(joint,prev,q,r*(u+.18f),r*u,tint*(.27f+.71f*t));
            prev=q;
        }
    }
    /** Build head, back and limb structures using the selected rig's bind pivots. */
    void detail(int id){
        const int group=(id-4)/5,style=(id-4)%5;
        const auto form=rig(id);
        const bool spider=form==Species::Spider;
        const auto* bind=DzRag::Bind[spider?0:int(form)-1];
        const int skull=spider?1:5,chest=spider?1:3;
        const V head=spider?V{31,0,29}:bind[5];
        const V back=spider?V{-21,0,38}:bind[3]+V{-9,0,15};
        const V crown=head+V{0,0,8};
        const float k=1+style*.12f;
        const V bone{176,148,104};
        for(float s:{-1.f,1.f}){
            const int hand=spider?(s<0?9:24):((form==Species::Hound?16:14)+(s<0?0:18));
            const V wrist=spider?V{64,s*26,54}:bind[hand];
            const V root=back+V{0,s*9,0};
            const V ear=crown+V{0,s*7,0};
            switch(group){
            case 0:
                for(int j=0;j<3+style;++j){
                    V cap=root+V{-float(j*4),s*(9+j*5),float(17+(j*17+style*7)%29)};
                    shaft(chest,root,cap,3,2,bone);
                    const float radius=10+j%3*3;
                    shaft(chest,cap,cap+V{0,0,6},radius,radius*.7f,tint*.49f);
                    shaft(chest,cap+V{0,0,6},cap+V{0,0,8},radius*.7f,2,tint*.72f);
                    shaft(chest,cap-V{0,0,3},cap,5,radius,tint*.95f);
                }
                break;
            case 1:
                for(int j=0;j<2+style;++j){
                    V jaw=head+V{10,s*(6+j*2),0};
                    horn(skull,jaw,jaw+V{15,s*5,-10},jaw+V{22+j*2.f,s*3,-31*k+j*4},4);
                }
                horn(skull,ear,ear+V{-10,s*13,12},ear+V{-36*k,s*17,13},6);
                break;
            case 2:
                for(int j=0;j<4+style;++j){
                    V p=root+V{-5,s*(j*4.f),float(13-j*5)};
                    shaft(chest,p+V{0,0,-12},p+V{2,s*5,4},16-j,12-j,tint*(.48f+j*.059f));
                    horn(chest,p,p+V{0,s*13,7},p+V{0,s*23,10},4);
                }
                shaft(skull,head+V{0,0,4},head+V{0,0,17},16,7,tint*.48f);
                horn(skull,ear,ear+V{-10,s*9,13},ear+V{-19,s*19,28},4);
                break;
            case 3:
                for(int j=0;j<5+style;++j){
                    V p=root+V{-3,s*(j*3.f),float(12-j*3)};
                    horn(chest,p,p+V{-16,s*10,12},p+V{-45*k,s*(16+j*4),float(42-j*6)},6);
                }
                break;
            case 4:
                for(int j=0;j<4+style;++j){
                    V p=root+V{0,s*(j*3.f),0},q=p+V{-8-j*2.f,s*(3+j*4.f),k*(17+(j*13+style*7)%23)};
                    shaft(chest,p,q,5,6,tint*(.24f+.04f*j));shaft(chest,q,q+unit(q-p)*14,6,0,tint*.8f);
                }
                break;
            case 5:{
                V last=ear;
                for(int j=1;j<=16;++j){
                    float t=j/16.f,angle=t*(3.6f+.46f*style);
                    V point=ear+V{-19*std::sin(angle),s*(43*t+10*std::sin(t*3)),18*(1-std::cos(angle))+6*t};
                    shaft(skull,last,point,11*(1.12f-t),10*(1-t),bone*(.43f+.41f*t+(j%2)*.11f));
                    last=point;
                }
                break;}
            case 6:{
                V p=ear;
                for(int j=0;j<4+style;++j){
                    V q=p+V{float(j%2?7:-9),s*8,9};
                    shaft(skull,p,q,5-j*.5f,4.6f-j*.5f,tint*.57f);
                    horn(skull,q,q+V{6,-s*4,9},q+V{12,-s*6,20},3);
                    p=q;
                }
                break;}
            case 7:
                for(int j=0;j<2+style;++j){
                    V p=wrist+V{0,s*(j*3.f),0};
                    horn(hand,p,p+V{19,s*(18+j*3),14},p+V{52*k,s*(12+j*4),-29+j*5.f},7);
                }
                break;
            case 8:{
                V apex=root+V{-22,s*47,49*k},prev=apex;
                horn(chest,root,apex+V{0,-s*18,0},apex+V{8,s*4,15},6);
                shaft(chest,root,apex,6,4,bone*.55f);
                for(int j=0;j<6;++j){
                    const float a=j*.34f;
                    V q=root+V{-31-j*5.f,s*(42+57*std::cos(a)),k*(52-77*std::sin(a))};
                    V notch=(prev+q)*.34f+apex*.32f;
                    for(V corner:{prev,q}){
                        face(chest,apex,corner,notch,tint*.40f);face(chest,apex,notch,corner,tint*.40f);
                    }
                    shaft(chest,apex,q,2.4f,.55f,tint*.73f);
                    prev=q;
                }
                face(chest,root,apex,prev,tint*.33f);face(chest,root,prev,apex,tint*.33f);
                break;}
            case 9:{
                V p=crown+V{-14,0,-31};
                for(int j=1;j<=16;++j){
                    float a=j*.19634954f;
                    V d{0,s*std::sin(a),-std::cos(a)},q=crown+V{-14,0,0}+d*31;
                    shaft(skull,p,q,2.4f,2.4f,tint);
                    if(j%(style%3+2)==0)shaft(skull,q,q+d*(14*k),3,0,bone);
                    p=q;
                }
                break;}
            }
            // Profile-specific growths remain attached to the animated wrist.
            if(style==0)horn(hand,wrist,wrist+V{0,s*10,12},wrist+V{-13,s*13,31},4);
            if(id==40){
                // Tapered chitin scales follow the curved blade roots.
                for(int j=0;j<4;++j){
                    V p=wrist+V{float(j*4-5),s*(j*2.f+2),float(j*2)};
                    const float radius=6.f+3.f*std::sin((j+1)*.68f);
                    shaft(hand,p,p+V{5,s*3,2},radius,radius-.6f,V{86,43,26}*(.65f+.16f*j));
                    shaft(hand,p+V{4,s*2,1},p+V{5,s*3,2},radius,radius*.98f,V{162,94,53});
                }
            }else if(style==1){
                for(int j=0;j<4;++j){
                    V p=wrist+V{0,0,j*4.f-5};
                    shaft(hand,p,p+V{0,0,4},10+j,9+j,tint*(.33f+j*.12f));
                }
            }
            if(style==2)horn(skull,ear,ear+V{5,s*13,10},ear+V{18,s*24,25},4);
            if(style==3)horn(chest,root,root+V{-10,s*25,22},root+V{-9,s*39,44},6);
            if(style==4)for(int j=0;j<3;++j)shaft(hand,wrist,wrist+V{22,s*(j*6.f),-25},4,0,bone);
        }
    }
};
/** Rework the loaded instance once, before allocating the renderer's topology. */
inline bool sculpt(Mesh& mesh,int id){
    if(id<0 || id>=Count)return false;
    const int bones[]={35,49,49,43};
    if(int(mesh.Bones)!=bones[int(rig(id))])return false;
    if(id<4)return true;
    // Biome variants keep donor skin weights. New crests follow the head or thorax.
    if(id>=64){
        constexpr V hues[]={{255,156,23},{242,54,32},{86,210,255},{201,89,255}};
        const V hue=hues[id-64];
        for(auto& v:mesh.Vertices){
            const float light=(v.Color[0]+v.Color[1]+v.Color[2])/765.f;
            const V c=v.Color[3]?hue:hue*(.06f+light*.85f)+V{1,1,1}*(light*light*89.f);
            v.Color[0]=channel(c.X);v.Color[1]=channel(c.Y);v.Color[2]=channel(c.Z);
        }
        Sculpt b{mesh,hue};
        const V head=id==65?V{-21,0,38}:DzRag::Bind[int(rig(id))-1][5];
        for(float side:{-1.f,1.f}){
            if(id==65){
                for(int j=0;j<4;++j){
                    V cap=head+V{float(13*j-12),side*12,18.f+6*(j%2)};
                    b.shaft(1,cap-V{0,0,24},cap,4,2,{141,96,55});
                    b.shaft(1,cap,cap+V{0,0,9},11,3,hue);
                }
            }else if(id==64){
                b.horn(5,head,head+V{-10,side*46,41},head+V{12,side*52,84},6);
                for(int j=1;j<=4;++j){
                    const float t=j*.18f;
                    V root=head+V{-20*t+32*t*t,side*(92*t-40*t*t),82*t+2*t*t};
                    b.horn(5,root,root+V{6,side*17,4},root+V{17,side*19,28},3);
                }
            }else{
                const V spine=DzRag::Bind[int(rig(id))-1][3];
                for(int j=0;j<6;++j){
                    V root=spine+V{-8,side*(6+j*2),float(j*7-13)};
                    b.horn(3,root,root+V{-24,side*14,9},root+V{-34,side*(13+j*3),float((id==66?16:37)+j*3)},5);
                }
                b.horn(5,head,head+V{12,side*31,12},head+V{31,side*20,id==66?-24.f:51.f},6);
            }
        }
        return mesh.Valid();
    }
    if(id>=54)return DzTen::build(mesh,id);
    const int group=(id-4)/5,style=(id-4)%5;
    const V tint=Tints[group]*(.69f+style*.055f);
    constexpr V tones[]={{.64f,.74f,.99f},{.93f,.73f,.52f},{.54f,.91f,.86f},{.81f,.5f,.65f},{.96f,.85f,.7f}};
    const V shade=tones[style];
    const bool spider=rig(id)==Species::Spider;
    const float centre=spider?27.f:DzRag::Bind[int(rig(id))-1][3].Z;
    for(auto& v:mesh.Vertices){
        float* p=v.Position;
        const float height=(p[2]-centre)/(spider?18.f:28.f);
        const float muscle=std::exp(-height*height);
        const float width=.94f+.029f*style+muscle*(.044f*group-.13f);
        const float depth=1+muscle*(.22f-.084f*style);
        p[1]*=width;p[0]*=depth;
        v.Normal[1]/=width;v.Normal[0]/=depth;
        const float light=(v.Color[0]+v.Color[1]+v.Color[2])/765.f;
        const float band=.42f+.18f*std::sin(.22f*p[2]+.12f*p[0]+style);
        const V c=v.Color[3]?tint:tint*(band*light)+V{shade.X*v.Color[0],shade.Y*v.Color[1],shade.Z*v.Color[2]}*.74f;
        v.Color[0]=channel(c.X);v.Color[1]=channel(c.Y);v.Color[2]=channel(c.Z);
    }
    Sculpt{mesh,tint}.detail(id);
    return mesh.Valid();
}
}
