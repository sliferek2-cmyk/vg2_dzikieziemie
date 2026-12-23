#pragma once
#include "SurvivalRagdoll.h"
#include <array>

/** Humanoid physical rig. The rest pose is sampled from the live IK solution at contact. */
namespace DzSentinel {
using namespace DzRag;
enum Joint {Pelvis,Chest,Skull,LHip,LKnee,LAnkle,LToe,RHip,RKnee,RAnkle,RToe,
    LShoulder,LElbow,LGrip,RShoulder,RElbow,RGrip,MidBlade,Tip,Boss,RimA,RimB,RimC,RimD,JointCount};
enum Piece {Torso,Helmet,LeftThigh,LeftShin,LeftBoot,RightThigh,RightShin,RightBoot,
    LeftArm,LeftSleeve,RightArm,RightSleeve,Blade,Buckler,PieceCount};
using Pose=std::array<V,JointCount>;
using Frames=std::array<M,PieceCount>;
/** Attach a paired arm and leg with bounded elbow, knee, shoulder and hip travel. */
inline void limbs(Body& body,int hip,int shoulder,int thigh,int arm){
    body.link(Pelvis,hip);body.link(Chest,hip);body.link(Chest,shoulder);body.link(Pelvis,shoulder);
    body.bone(hip,hip+1,thigh,thigh);
    body.bone(hip+1,hip+2,thigh+1,thigh+1);
    body.bone(hip+2,hip+3,thigh+2,thigh+2);
    body.bone(shoulder,shoulder+1,arm,arm);
    body.bone(shoulder+1,shoulder+2,arm+1,arm+1);
    body.links.push_back({hip,hip+2,33,86});
    body.links.push_back({hip+1,hip+3,32,55});
    body.links.push_back({shoulder,shoulder+2,19,69});
    body.links.push_back({Chest,hip+1,44,96});
    body.links.push_back({Pelvis,shoulder+1,22,93});
}
/** Keep the sword straight and the shield rim planar with four collision samples. */
inline void equipment(Body& body){
    body.bone(RGrip,Tip,Blade,Blade);
    body.link(RGrip,MidBlade);body.link(MidBlade,Tip);
    body.links.push_back({RElbow,Tip,78,139});
    body.bone(LGrip,Boss,Buckler,Buckler);
    for(int i=RimA;i<=RimD;i++){
        body.link(LGrip,i);body.link(Boss,i);
        for(int j=RimA;j<i;j++)body.link(j,i);
    }
}
/** Initialize 24 weighted collision bodies with a directional impulse concentrated on the chest. */
inline void launch(Body& body,const Pose& pose,V direction,float power){
    body=Body{};
    constexpr float radii[]={18,23,20,11,11,9,8,11,11,9,8,14,10,8,14,10,8,4,4,10,5,5,5,5};
    constexpr float kg[]={14,21,6,6,4,2,1,6,4,2,1,3,2,1,3,2,1,1,.6f,2,1,1,1,1};
    for(int i=0;i<JointCount;i++){
        body.add(pose[i],radii[i],1.f/kg[i]);
        const float h=std::clamp(pose[i].Z/140.f,0.f,1.f);
        body.nodes[i].old=pose[i]-(direction*(power*h)+V{0,0,23*h})*Dt;
    }
    body.sideA=LShoulder;body.sideB=RShoulder;
    body.bone(Pelvis,Chest,Torso,Torso);body.bone(Chest,Skull,Helmet,Helmet);
    body.link(LHip,RHip);body.link(LShoulder,RShoulder);
    body.link(LHip,RShoulder,.96f,1.04f);body.link(RHip,LShoulder,.96f,1.04f);
    body.links.push_back({Pelvis,Skull,66,82});
    limbs(body,LHip,LShoulder,LeftThigh,LeftArm);
    limbs(body,RHip,RShoulder,RightThigh,RightArm);
    equipment(body);
}
/** Apply the sword impulse to the existing body, preserving contacts and momentum. */
inline void finishImpulse(Body& body,V impulse){
    auto& chest=body.nodes[Chest];
    chest.old=chest.old-impulse*Dt;
}
/** Recover shield twist from its two perpendicular rim diameters. */
inline M shieldFrame(const Body& body){
    auto basis=[&](bool rest){
        auto at=[&](int i){return rest?body.nodes[i].rest:body.nodes[i].p;};
        V a=unit(at(RimA)-at(RimC)),n=unit(cross(a,at(RimB)-at(RimD)));
        return std::array<V,3>{a,cross(n,a),n};
    };
    auto u=basis(true),v=basis(false);
    auto rot=[&](V a){return v[0]*dot(a,u[0])+v[1]*dot(a,u[1])+v[2]*dot(a,u[2]);};
    V x=rot({1,0,0}),y=rot({0,1,0}),z=rot({0,0,1});
    V t=body.nodes[LGrip].p-rot(body.nodes[LGrip].rest);
    return M{{x.X,y.X,z.X,t.X,x.Y,y.Y,z.Y,t.Y,x.Z,y.Z,z.Z,t.Z}};
}
/** Drive the feet, pelvis and torso toward standing with damped joint motors.
 * Apply before each fixed physics step so contacts and joint limits still win.
 */
inline void recover(Body& body,float remaining){
    if(remaining<=0 || remaining>=.48f)return;
    const float t=1-remaining/.48f;
    for(int i=0;i<JointCount;i++){
        auto& q=body.nodes[i];
        const float delay=i==Skull?.16f:i==Chest?.08f:0;
        const float stiffness=.22f*DzTarantula::Ease((t-delay)*1.6f);
        const V v=(q.p-q.old)*.51f+(q.rest-q.p)*stiffness;
        q.old=q.p-v*std::min(1.f,6.f/std::max(.001f,length(v)));
    }
}
/** Roll over the shoulders, tuck knees and extend into the original facing.
 * Positions stay relative to the stationary physics origin. */
inline void backwardRoll(Body& body,float t,float distance){
    const auto ease=[](float v){return DzTarantula::Ease(std::clamp(v,0.f,1.f));};
    const float spin=ease((t-.03f)/.87f),rise=ease((t-.70f)/.29f);
    const float angle=1.57f+4.713185f*spin;
    const float tuck=ease(t/.18f)*(1-rise);
    const float c=std::cos(angle),s=std::sin(angle);
    const V centre{-distance-27*(1-ease(t/.46f)),0,
        22+66*std::max(0.f,-c)+63*rise};
    for(int i=0;i<JointCount;i++){
        auto& q=body.nodes[i];
        V p=q.rest-body.nodes[Pelvis].rest;
        if(i==Skull)p=p*(1-tuck)+V{34,0,60}*tuck;
        if(i==LKnee || i==RKnee)p=p*(1-tuck)+V{43,p.Y,6}*tuck;
        if(i==LAnkle || i==RAnkle || i==LToe || i==RToe)
            p=p*(1-tuck)+V{i==LToe || i==RToe?27.f:12.f,p.Y,-25}*tuck;
        V goal=centre+V{c*p.X-s*p.Z,p.Y,s*p.X+c*p.Z};
        goal.Z=std::max(q.radius,goal.Z);
        V speed=(q.p-q.old)*.45f+(goal-q.p)*(.34f*ease(t/.13f));
        q.old=q.p-speed*std::min(1.f,12.f/std::max(.001f,length(speed)));
    }
}
/** Roll around the spine from supine, then unfold onto the feet.
 * The player uses a stationary origin. Moving guard capsules already carry travel. */
inline void shoulderRoll(Body& body,float t,float distance,int side){
    const auto ease=[](float v){return DzTarantula::Ease(std::clamp(v,0.f,1.f));};
    const float spin=-side*6.283185f*ease(t/.77f);
    const float rise=ease((t-.68f)/.32f),pitch=1.570796f*(1-rise);
    const float tuck=ease(t/.18f)*(1-rise);
    const float c=std::cos(pitch),s=std::sin(pitch),u=std::cos(spin),v=std::sin(spin);
    const V centre{-26*(1-rise),side*distance,23+62*rise+11*tuck};
    for(int i=0;i<JointCount;i++){
        auto& q=body.nodes[i];
        V p=q.rest-body.nodes[Pelvis].rest;
        if(i==Skull)p=p*(1-tuck)+V{20,0,72}*tuck;
        if(i==LKnee || i==RKnee)p=p*(1-tuck)+V{33,p.Y,-25}*tuck;
        if(i==LAnkle || i==RAnkle || i==LToe || i==RToe)
            p=p*(1-tuck)+V{i==LToe || i==RToe?15.f:0.f,p.Y,-53}*tuck;
        const float h=s*p.X+c*p.Z;
        V goal=centre+V{c*p.X-s*p.Z,u*p.Y-v*h,v*p.Y+u*h};
        goal.Z=std::max(q.radius,goal.Z);
        const V speed=(q.p-q.old)*.45f+(goal-q.p)*(.34f*ease(t/.12f));
        q.old=q.p-speed*std::min(1.f,12.f/std::max(.001f,length(speed)));
    }
}
/** Raise the buckler over the chest and extend a boot from the supine pose. */
inline void groundPose(Body& body,float lift,float kick){
    const V hip=body.nodes[Pelvis].p;
    const auto drive=[&](int i,V offset,float strength){
        auto& q=body.nodes[i];V delta=hip+offset-q.p;
        q.old=q.p-(q.p-q.old)*.62f-delta*(strength*std::min(.23f,7.f/std::max(.01f,length(delta))));
    };
    if(lift>0){
        V hand{-22,-9,45};
        drive(LGrip,hand,lift);drive(Boss,hand+V{0,0,14},lift);
        drive(RimA,hand+V{38,0,9},lift);drive(RimC,hand+V{-38,0,9},lift);
        drive(RimB,hand+V{0,38,9},lift);drive(RimD,hand+V{0,-38,9},lift);
    }
    if(kick>0){
        drive(RKnee,{26+11*kick,14,32-12*kick},1);
        drive(RAnkle,{28+50*kick,12,35},1);
        drive(RToe,{40+50*kick,12,44},1);
    }
}
/** Skin the captured stance using the solved segment frames, including during recovery. */
inline Frames frames(const Body& body){
    Frames out{};
    for(auto part:body.parts)out[part.first]=body.transform(part);
    out[Buckler]=shieldFrame(body);
    return out;
}
/** Transform normals as directions, keeping the original mesh immutable. */
inline void skinVertex(const DzBestiary::Vertex& vertex,const Frames& pose,V& p,V& n){
    const auto& m=pose[vertex.Joint[0]];
    const auto* x=vertex.Position;const auto* d=vertex.Normal;
    p=Apply(m,{x[0],x[1],x[2]});
    n=Apply(m,{d[0],d[1],d[2]})-Apply(m,{});
}
}
