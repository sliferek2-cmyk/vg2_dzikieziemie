#pragma once
#include "SurvivalSentinel.h"
#include "SurvivalTen.h"
#include "SurvivalSentinelRag.h"
#include "SurvivalSickle.h"

/** Original closed-helmet militia, in centimetres, +X forward and +Y sword hand. */
namespace DzSentinel {
using namespace DzRag;
constexpr V steel{126,148,167},dark{35,38,47},brass{215,161,78},hide{72,46,38};
constexpr V liveries[]={{30,115,128},{132,64,155},{190,94,31},{183,31,42}};
/** Wrap four segmented glove fingers and an opposing thumb around the grip axis. */
inline void gauntlet(DzTen::Maker& m,int part,V palm,V axis,V out){
    V across=unit(cross(axis,out));
    m.form(part,palm-axis*7-out*3,palm+axis*7-out*3,5,5,hide);
    for(int i=0;i<4;i++){
        V q=palm+axis*(3.f*i-4.5f);
        V knuckle=q+across*4+out*2;
        m.form(part,q+across*3-out*5,knuckle,2,1.8f,steel);
        m.form(part,knuckle-out,q-across*3+out*3,1.8f,1.7f,hide);
    }
    m.form(part,palm+axis*6-across*4-out*3,palm+axis*2-across*3+out*5,2.4f,2,hide);
}
/** Forge a tapered diamond section with distinct bevels and a pointed end. */
inline void forged(DzTen::Maker& m,V hand,V dir,V edge){
    V normal=unit(cross(dir,edge));
    V ring[]={edge*3.6f,normal*.85f,edge*(-3.6f),normal*(-.85f)};
    auto& mesh=m.mesh;
    for(int i=0;i<4;i++){
        V a=ring[i],b=ring[(i+1)%4],n=unit(cross(b-a,dir));
        int k=int(mesh.Vertices.size());
        for(V p:{dir*11+a,dir*11+b,dir*88+a*.64f,dir*88+b*.64f,dir*104}){
            p=p+hand;
            mesh.Vertices.push_back({{p.X,p.Y,p.Z},{n.X,n.Y,n.Z},{183,196,207,0},{Blade,0,0,0},{1,0,0,0}});
        }
        mesh.Indices.insert(mesh.Indices.end(),{k,k+2,k+1,k+1,k+2,k+3,k+2,k+4,k+3});
    }
}
/** Reinforce the wooden face with iron bands and a riveted rim. */
inline void reinforce(DzTen::Maker& m,V p,V n,V u,V z){
    for(int i=0;i<12;i++){
        float angle=i*.523598776f;
        V radial=u*std::cos(angle)+z*std::sin(angle);
        V tangent=cross(n,radial);
        V rim=p+n*3+radial*37;
        m.form(Buckler,rim-tangent*13,rim+tangent*13,3,3,steel);
        m.bulb(Buckler,rim+n*2,{1.7f,1.7f,1.7f},brass);
        if(i%3==0)m.form(Buckler,p+n*8,p+n*3+radial*38,2,2,steel);
    }
}
/** Build a shield from overlapping discs, a metal boss and four rivets. */
inline void shield(DzTen::Maker& m,V hand,V cloth,float lift,Pose& pose,bool detailed=false){
    V n=unit({.65f+.35f*lift,-.76f*(1-lift),0}),u={-n.Y,n.X,0},z={0,0,1};
    V p=hand+n*9;
    if(detailed){
        gauntlet(m,Buckler,hand,z,n);
        m.form(Buckler,hand-z*12,hand+z*12,2,2,hide);
        reinforce(m,p,n,u,z);
    }
    pose[Boss]=p+n*5;
    pose[RimA]=p+u*38;pose[RimB]=p+z*38;
    pose[RimC]=p-u*38;pose[RimD]=p-z*38;
    m.form(Buckler,p-n*5,p+n*5,41,41,brass);
    m.form(Buckler,p-n*5,p+n*7,37,37,cloth);
    m.form(Buckler,p+n*5,p+n*14,12,12,steel);
    for(float side:{-1.f,1.f}){
        m.bulb(Buckler,p+n*5+u*(side*30),{3,3,3},brass);
        m.bulb(Buckler,p+n*5+z*(side*30),{3,3,3},brass);
    }
}
/** Sword follows the warning, return stroke or selected parry plane. */
inline void sword(DzTen::Maker& m,V hand,V dir,Pose& pose,bool detailed=false){
    pose[MidBlade]=hand+dir*52;pose[Tip]=hand+dir*104;
    V edge=unit(cross(dir,{0,1,0}));
    m.form(Blade,hand-dir*19,hand+dir*11,3,3,hide);
    V guard=hand+dir*10;
    m.form(Blade,guard-edge*15,guard+edge*15,3,3,brass);
    m.bulb(Blade,hand-dir*18,{5,5,5},brass);
    if(detailed){
        gauntlet(m,Blade,hand,dir,unit(cross(dir,edge)));
        for(float side:{-1.f,1.f})
            m.form(Blade,guard+edge*(side*9),guard+edge*(side*18)+dir*6,2.4f,2,steel);
        forged(m,hand,dir,edge);
        return;
    }
    m.form(Blade,guard-dir*4,guard+dir*94,3.8f,2.4f,{214,230,242},.65f);
}
/** Two-bone arm and articulated pauldrons. */
inline void arm(DzTen::Maker& m,V root,V& hand,float side,V cloth,Pose& pose,bool detailed=false,bool underlayer=false){
    V elbow=DzSickle::solve(root,hand,{-1,side,-1},35,34);
    const int base=side<0?LShoulder:RShoulder,part=side<0?LeftArm:RightArm;
    pose[base]=root;pose[base+1]=elbow;pose[base+2]=hand;
    if(detailed){
        m.form(part,root,elbow,10,9,cloth,.17f);
        m.form(part+1,elbow,hand,8,7,steel,.31f);
        if(underlayer)m.bulb(part,root,{10,11,10},cloth);
        else{
            m.bulb(part,root,{14,14,12},steel);
            m.bulb(part,root-V{0,0,6},{15,15,3},brass);
        }
        m.bulb(part+1,elbow,{8,8,8},dark);
        m.bulb(part+1,hand+(elbow-hand)*.14f,{6,6,6},hide);
        return;
    }
    m.form(part,root,elbow,11,11,cloth);m.form(part+1,elbow,hand,10,9,steel,.24f);
    m.bulb(part,root,{17,16,13},steel);m.bulb(part,root-V{0,0,7},{18,17,4},brass);
    m.bulb(part+1,elbow,{9,9,9},dark);m.bulb(part+1,hand,{8,7,9},hide);
}
/** Distinct skin tones for the three patrol roles. */
constexpr V complexions[]={{64,72,48},{56,66,21},{21,52,40}};
/** Four inset atlas tiles. Compute once from bind coordinates, never from a fallen pose. */
inline std::array<float,2> orcUV(const DzBestiary::Vertex& vertex){
    const auto* c=vertex.Color;
    const int part=vertex.Joint[0];
    const bool green=c[1]>c[0] && c[1]>c[2];
    const bool dyed=(c[2]>c[0]*2 && c[1]>c[0]*2) || (c[2]>c[1]*1.7f && c[0]>c[1]) ||
        (c[0]>c[1]*1.45f && c[1]>c[2]*2 && c[0]>90);
    const int tile=dyed?3:green?0:(part==Blade || (c[2]>=c[0] && c[2]-c[0]<65) ||
        (c[0]>c[1] && c[1]>c[2]*1.65f))?1:(c[0]>c[1] && c[1]>c[2])?2:3;
    const float* p=vertex.Position;
    const float dx=p[0]-(part==Helmet?11.f:0.f),dz=p[2]-(part==Helmet?166.f:93.f);
    const float size=part==Helmet?85.f:235.f;
    const float u=std::clamp(.5f+(p[1]+.31f*dx)/size,.04f,.96f);
    const float v=std::clamp(.5f-(dz+.29f*dx)/size,.04f,.96f);
    return {{.5f*(float(tile%2)+u),.5f*(float(tile/2)+v)}};
}
/** Raise two uneven healed cuts across the brow and cheek, mirrored by clan. */
inline void scars(DzTen::Maker& m,V h,int rank){
    const float side=rank==1?-1.f:1.f;
    const V welt{157,69,48};
    m.form(Helmet,h+V{11,10*side,13},h+V{15,11*side,6},.36f,1.15f,welt);
    m.form(Helmet,h+V{15,11*side,6},h+V{18,7*side,3},1.15f,.44f,welt);
    m.form(Helmet,h+V{17,9*side,0},h+V{16,12*side,-6},.91f,.23f,welt);
    if(rank==2)m.form(Helmet,h+V{16,-12,-4},h+V{23,-5,-9},.88f,.28f,welt);
}
/** Overlap abdominal lames, fasten with rivets and score the breastplate. */
inline void wornPlate(DzTen::Maker& m,V chest){
    for(int i=0;i<3;i++){
        V centre=chest+V{4,0,float(-12-i*7)};
        m.bulb(Torso,centre,{20.f-i,28.f-i,7},V{85,91,96});
        m.bulb(Torso,centre-V{0,0,3},{20.f-i,28.f-i,4},V{130,99,53});
        for(float side:{-1.f,1.f})
            m.bulb(Torso,centre+V{17.f-i,side*13,0},{1.6f,1.6f,1.6f},brass);
    }
    for(int i=0;i<3;i++)
        m.form(Torso,chest+V{19,float(9+3*i),6},chest+V{23,float(-2+4*i),-10},.26f,.71f,V{165,167,174});
}
/** Unequal teeth anchored in a curved gum line, with a chipped incisor. */
inline void snarl(DzTen::Maker& m,V h,int rank){
    m.bulb(Helmet,h+V{21,0,-8},{2.9f,9,2.4f},{15,10,9});
    for(int i=-3;i<=3;i++){
        const float side=1.84f*i,depth=24-.06f*side*side;
        const float chip=i==rank-1?.78f:0.f;
        m.form(Helmet,h+V{depth-.5f,side,-6.1f},h+V{depth,side+.12f*i,-8.55f+chip},
               .86f,.95f,{202,173,116},.19f);
        if(i!=2)m.form(Helmet,h+V{depth-.7f,side,-10},h+V{depth+.2f,side-.46f,-8.12f+.17f*i},
                        .74f,.85f,{182,155,102},.28f);
    }
}
/** Layer the brow ridge, set one eyelid lower and fold the cheek into the lip. */
inline void creases(DzTen::Maker& m,V h,V skin,float side,int rank){
    const float slump=side>0?float(rank+1)*.52f:0.f;
    m.form(Helmet,h+V{19,side,4.7f},h+V{12,13*side,7-slump},4.3f,3.8f,skin);
    m.form(Helmet,h+V{19,2*side,3.6f-slump},h+V{15,11*side,5-slump},1.4f,1.3f,skin*.86f);
    m.form(Helmet,h+V{18,3*side,.6f},h+V{16,10*side,-.2f},.84f,.76f,skin*.59f);
    m.form(Helmet,h+V{21,4*side,-3},h+V{18,11*side,-10+slump},2.1f,1.86f,skin);
    m.form(Helmet,h+V{21,5*side,-4},h+V{19,10*side,-9},.46f,.49f,skin*.4f);
    m.form(Helmet,h+V{16,side,12},h+V{19,2*side,5},1.4f,1.6f,skin*.88f);
}
/** Sculpt the brow, broad nose, tusks, long ears and asymmetric clan markings. */
inline void orcHead(DzTen::Maker& m,V h,int rank,V paint){
    const auto start=m.mesh.Vertices.size();
    const V flesh=complexions[rank],shadow=flesh*.63f,ivory{245,223,174},ink{24,18,16};
    h=h+V{6,0,-1};
    m.bulb(Helmet,h,{16,15,18},flesh);
    m.bulb(Helmet,h+V{7,0,-10},{14,14,10},shadow);
    m.bulb(Helmet,h+V{13,0,-11},{10,13,8},flesh);
    m.bulb(Helmet,h+V{16,0,-6},{7,11,3.8f},shadow);
    snarl(m,h,rank);
    for(float s:{-1.f,1.f}){
        creases(m,h,flesh,s,rank);
        m.form(Helmet,h+V{17,3*s,1},h+V{15,10*s,.1f},1.12f,1.1f,shadow);
        m.form(Helmet,h+V{15,11*s,-2},h+V{19,7*s,-7},1.8f,1.6f,flesh);
        m.form(Helmet,h+V{21,4*s,-5},h+V{20,9*s,-9},.46f,.51f,shadow);
        m.form(Helmet,h+V{21,0,-10},h+V{21,8*s,-9},1.3f,1.5f,shadow);
        m.spike(Helmet,h+V{-2,11*s,0},h+V{-12,30*s,12},6.6f,flesh);
        m.spike(Helmet,h+V{2,13*s,1},h+V{-8,25*s,9},3.4f,shadow);
        m.bulb(Helmet,h+V{11,10*s,-3},{6,5,5},flesh*1.1f);
        m.bulb(Helmet,h+V{14,6*s,2},{3.7f,5,3.2f},ink);
        m.bulb(Helmet,h+V{17,6*s,2},{1.35f,2.3f,1.25f},{170,134,68},true);
        m.bulb(Helmet,h+V{18.25f,5.7f*s,2},{.57f,.62f,1.3f},ink);
        m.form(Helmet,h+V{18,s,3.1f},h+V{10,14*s,8},3.7f,3.4f,flesh*.91f);
        m.spike(Helmet,h+V{21,8*s,-12},h+V{23,10*s,float(rank*2-5)},1.65f,ivory);
        m.form(Helmet,h+V{16,10*s,-2},h+V{12,14*s,-10},1.6f,1.3f,paint);
        m.bulb(Helmet,h+V{18,3*s,-3},{3.5f,3,2.7f},shadow);
        m.bulb(Helmet,h+V{21,3*s,-4},{.85f,1.3f,.88f},ink);
    }
    m.form(Helmet,h+V{14,0,7},h+V{22,1,-2},3.9f,4.6f,flesh);
    scars(m,h,rank);
    if(rank==0){
        for(int i=-2;i<=2;++i)m.spike(Helmet,h+V{float(i*5),0,13},h+V{float(i*6-7),0,float(30-i*i*2)},4.8f,ink);
    }else if(rank==1){
        m.bulb(Helmet,h+V{-3,0,11},{16,16,10},hide);
        m.bulb(Helmet,h+V{-1,0,10},{17,17,3.8f},paint);
        for(float s:{-1.f,1.f})m.spike(Helmet,h+V{0,12*s,13},h+V{4,23*s,29},5,ivory);
    }else{
        m.form(Helmet,h+V{17,-2,7},h+V{5,-3,19},2.4f,2.4f,paint);
        for(int i=-2;i<=2;i++)m.spike(Helmet,h+V{14,float(i*4),-15},h+V{10,float(i*5),float(-32+i*i*2)},3.8f,ink);
    }
    // Scale around the neck attachment and transform normals by inverse transpose.
    const V scale{.66f,.66f+.035f*rank,.74f};
    for(auto i=start;i<m.mesh.Vertices.size();++i){
        auto& v=m.mesh.Vertices[i];
        auto* p=v.Position;
        p[0]=h.X+(p[0]-h.X)*scale.X;
        p[1]=h.Y+(p[1]-h.Y)*scale.Y;
        p[2]=h.Z-3+(p[2]-h.Z)*scale.Z;
        auto* n=v.Normal;
        V t=unit({n[0]/scale.X,n[1]/scale.Y,n[2]/scale.Z});
        n[0]=t.X;n[1]=t.Y;n[2]=t.Z;
    }
}
/** Fit visible irises and broken lower canines into the recesses of the imported face. */
inline void ironFeatures(DzTen::Maker& m,V chest,int rank){
    V origin=chest-V{0,0,49};
    // Joint slot 1 has zero weight and records the local face attachment.
    size_t first=m.mesh.Vertices.size();
    auto mark=[&](uint8_t group){
        for(;first<m.mesh.Vertices.size();++first)m.mesh.Vertices[first].Joint[1]=group;
    };
    m.bulb(Helmet,origin+V{17.2f,0,73.6f},{1.6f,6.2f,3.45f},{27,9,10});
    mark(3);
    m.bulb(Helmet,origin+V{17.8f,0,72},{1.15f,3.85f,.81f},{125,48,41});
    mark(2);
    for(float side:{-1.f,1.f}){
        V eye=origin+V{15.9f,4.1f*side,82.65f};
        m.bulb(Helmet,eye,{1.14f,1.81f,.87f},{28,18,12});
        m.bulb(Helmet,eye+V{1,0,0},{.43f,.83f,.62f},{222,129,28},true);
        m.bulb(Helmet,eye+V{1.4f,0,0},{.18f,.31f,.55f},{9,7,5});
        mark(1);
        float tip=rank==1 && side<0?75:77.f+rank;
        m.spike(Helmet,origin+V{19.4f,5*side,71},origin+V{20,5.6f*side,tip},1.29f,{211,188,140});
        mark(2);
    }
    for(int i=-2;i<=2;++i){
        float depth=17.7f-.16f*float(i*i);
        m.form(Helmet,origin+V{depth,1.5f*i,74.9f},origin+V{depth+.7f,1.45f*i,72.9f+.25f*(i==rank)},.74f,.79f,{194,172,119},.16f);
    }
}
/** Keep the same vertex layout through movement, guard, strike and recovery. */
inline void build(DzBestiary::Mesh& mesh,const Fighter& f,const DzNight::Enemy& b,float speed,Pose& pose,int limp=-1){
    mesh.Vertices.clear();mesh.Indices.clear();
    DzTen::Maker m{mesh,0,nullptr,{},{}};
    V cloth=liveries[std::clamp(f.rank,0,3)];
    const bool orc=f.orc && f.rank>=0 && f.rank<3;
    float gait=std::min(1.f,speed/150.f),stride=std::sin(f.step)*gait;
    float tell=b.Telegraph?std::clamp(1-b.Delay/b.profile().Warning,0.f,1.f):0.f;
    float hit=b.Telegraph?std::clamp((tell-.62f)/.38f,0.f,1.f):
        (!b.Stunned && b.Delay>0?std::clamp((b.Delay-b.profile().Recovery+.26f)/.26f,0.f,1.f):0);
    const float bash=f.assault.extension,execution=f.assault.execution;
    const float chop=DzTarantula::Ease((execution-.62f)/.38f);
    const float wind=DzTarantula::Ease(execution/.56f);
    if(f.assault.shield || execution>0)tell=hit=0;
    float block=f.intent==Reply::Shield?f.lift():0,parry=f.intent==Reply::Blade?f.lift():0;
    block=std::max(block,bash);
    V hip{9*chop,0,85-4*std::abs(stride)-15*chop},chest=hip+V{4+11*hit-42*f.recoil+17*bash+21*chop,0,45-9*chop};
    if(limp>=0){
        const float drop=7*gait*(.5f+(limp==0?.5f:-.5f)*std::cos(f.step));
        hip.Z-=drop;chest.Z-=drop;
    }
    pose[Pelvis]=hip;pose[Chest]=chest;
    for(float s:{-1.f,1.f}){
        const float strideScale=limp==(s<0?0:1)?.5f:1.f;
        V foot{s*(14+stride*24*strideScale),s*18,8+14*strideScale*gait*std::max(0.f,s*std::cos(f.step))},socket=hip+V{0,s*12,0};
        V knee=DzSickle::solve(socket,foot,{1,.15f*s,0},44,43);
        const int base=s<0?LHip:RHip,part=s<0?LeftThigh:RightThigh;
        pose[base]=socket;pose[base+1]=knee;pose[base+2]=foot;pose[base+3]=foot+V{16,0,0};
        if(orc){
            m.form(part,socket,knee,11,10,dark,.19f);
            m.form(part+1,knee,foot,8,8,steel,.28f);
            m.bulb(part,knee,{9,9,8},steel);
            m.bulb(part+2,foot+V{6,0,0},{16,7,8},hide);
            m.bulb(part+2,foot+V{7,0,-5},{16,7,3},dark);
            continue;
        }
        m.form(part,socket,knee,12,12,dark);m.form(part+1,knee,foot,10,10,steel,.24f);
        m.bulb(part,knee,{12,11,10},brass);m.bulb(part+2,foot+V{6,0,0},{18,10,9},hide);
    }
    if(orc && f.ironBust){
        // Closed cloth torso and collar remain behind every removable armour section.
        m.form(Torso,hip-V{0,0,15},chest+V{0,0,16},16,20,cloth,-.16f);
        m.bulb(Torso,chest-V{0,0,7},{17,24,21},cloth);
        m.bulb(Torso,chest+V{0,0,5},{12,22,10},cloth);
        m.bulb(Torso,chest+V{3,0,16},{12,13,12},dark);
        m.bulb(Torso,hip,{19,24,12},hide);
        ironFeatures(m,chest,f.rank);
    }else if(orc){
        m.form(Torso,hip-V{0,0,16},chest+V{0,0,19},18,21,cloth,-.18f);
        m.bulb(Torso,chest-V{0,0,6},{21,26.f+f.rank,26},steel);
        m.bulb(Torso,hip+V{0,0,7},{20,22,6},hide);
        m.bulb(Torso,chest+V{3,0,17},{12,14,12},cloth);
    }else{
    m.form(0,hip-V{0,0,27},chest+V{0,0,18},22,26,cloth,.12f);
    m.bulb(0,chest-V{0,0,8},{22,28,30},steel);
    m.bulb(0,hip+V{0,0,7},{24,26,7},hide);
    m.bulb(0,chest+V{0,0,17},{16,19,10},cloth);
    }
    V head=chest+V{1,0,36};
    pose[Skull]=head;
    if(orc && !f.ironBust){
        orcHead(m,head,f.rank,cloth);
        wornPlate(m,chest);
        m.form(Torso,chest+V{20,-20,15},hip+V{20,18,3},4.4f,5.3f,hide);
        for(float s:{-1.f,1.f}){
            const int part=s<0?LeftArm:RightArm;
            V root=chest+V{0,26*s,5};
            m.spike(part,root+V{0,6*s,9},root+V{-3,13*s,26},5.3f,DzTen::bone);
            m.spike(part,root+V{6,10*s,6},root+V{12,22*s,15},4,DzTen::bone);
        }
    }else if(!orc){
        m.bulb(Helmet,head,{17,16,21},steel);
        m.bulb(Helmet,head+V{8,0,0},{12,15,12},dark);
        m.bulb(Helmet,head+V{4,0,6},{17,17,4},brass);
        m.bulb(Helmet,head+V{10,0,-8},{10,13,9},steel);
        m.bulb(Helmet,head+V{19,0,-1},{2,2,12},brass);
        m.spike(Helmet,head+V{0,0,17},head+V{-20,0,32},7,cloth);
    }
    V left=chest+V{23+28*block+9*bash,-43+32*block,-31+26*block};
    arm(m,chest+V{0,-26,5},left,-1,cloth,pose,orc,f.ironBust);shield(m,left,cloth,block,pose,orc);
    float lead=b.leadLeft()?-1.f:1.f;
    V hand=chest+V{26+34*hit,39-35*hit,-26+40*tell+21*hit};
    V dir={.54f,lead*(.38f+tell*.7f-hit),.89f+tell*.24f-hit*1.12f};
    dir.X+=hit*1.05f;
    float flank=f.side==Cut::Left?-1.f:f.side==Cut::Right?1.f:0;
    float height=f.side==Cut::Up?1.f:f.side==Cut::Down?-1.f:0;
    hand=hand*(1-parry)+(chest+V{44,flank*40+12,32*height})*parry;
    dir=dir*(1-parry)+V{.18f,-std::abs(height)-.15f*flank,1-std::abs(height)}*parry;
    if(execution>0){
        hand=hand*(1-wind)+(chest+V{28+24*chop,12,52-69*chop})*wind;
        dir=dir*(1-wind)+V{.12f+.88f*chop,0,1.3f-2.25f*chop}*wind;
    }
    arm(m,chest+V{0,26,5},hand,1,cloth,pose,orc,f.ironBust);sword(m,hand,unit(dir),pose,orc);
}
}
