#pragma once
#include "SurvivalTarantula.h"
#include "SurvivalCombatModel.h"

/** Retarget the fall in mesh space while retaining the authored joint articulation. */
namespace DzFall {
using DzCombat::Species;
using DzTarantula::Point;
using DzTarantula::Apply;
using DzTarantula::Hinge;
using DzTarantula::Ease;
using DzBestiary::Matrix;
struct Rig {Point Hip,Head; float Duration,Travel,Bounce;};
/** Converted inverse-bind landmarks in cm and species-specific impact response. */
inline Rig ProfileFor(Species S){
    if(S==Species::Hound) return {{-5,0,91},{20,0,164},.86f,51,.10f};
    if(S==Species::Warden) return {{0,0,115},{18,0,205},1.16f,28,.065f};
    return {{-7,0,96},{21,0,164},1.52f,63,.025f};
}
/** Compose a rigid correction on the left of a skinning matrix. */
inline Matrix Compose(const Matrix& A,const Matrix& B){
    Matrix C{};
    for(int R=0;R<3;++R) for(int K=0;K<4;++K){
        float& V=C.M[4*R+K];
        V=K==3?A.M[R*4+3]:0.f;
        for(int J=0;J<3;++J) V+=A.M[4*R+J]*B.M[4*J+K];
    }
    return C;
}
/** Remove the authored lean about the pelvis without spinning the actor's yaw. */
inline Matrix Upright(Point Hip,Point Head){
    const float X=Head.X-Hip.X,Y=Head.Y-Hip.Y,L=std::hypot(X,Y);
    if(L<.001f) return Hinge(Hip,Hip,1,0,0);
    return Hinge(Hip,Hip,X/L,Y/L,std::atan2(L,Head.Z-Hip.Z));
}
/** Roll about the straightened spine so the low arm cannot prop up the corpse. */
inline Matrix Roll(Point P,float X,float Y,float T){
    const float A=std::atan2(X>0?Y:-Y,std::abs(X))*Ease((T-.12f)/.52f);
    const float C=std::cos(A),S=std::sin(A);
    return Matrix{{C,-S,0,P.X*(1-C)+P.Y*S,S,C,0,P.Y*(1-C)-P.X*S,0,0,1,0}};
}
/** Drive recoil, tipping, ground impact and damped recovery from a frozen unit impulse. */
inline void Animate(Species S,const DzBestiary::Mesh& Model,const Matrix* Last,Matrix* Out,
                    float Seconds,float X,float Y,float Damage){
    const auto RigData=ProfileFor(S);
    const float T=std::clamp(Seconds/RigData.Duration,0.f,1.f);
    Model.Sample(3,T,Out);
    const auto Hip=Apply(Out[1],RigData.Hip);
    const auto Straight=Upright(Hip,Apply(Out[5],RigData.Head));
    const float Force=std::clamp(Damage/44.f,.4f,1.25f);
    const float Slide=RigData.Travel*(.65f+.35f*Force)*(.34f*Ease(T/.22f)+.66f*Ease(T/.84f));
    const Point Dest{RigData.Hip.X+X*Slide,Y*Slide,Hip.Z};
    const float Kick=.21f*Force*Ease(T/.15f)*(1-Ease((T-.15f)/.32f));
    const float Impact=RigData.Bounce*std::sin(3.141593f*Ease((T-.76f)/.24f));
    const float Tilt=1.54f*Ease((T-.15f)/.61f)+Kick-Impact;
    const auto Body=Compose(Hinge(Hip,Dest,X,Y,-Tilt),Compose(Roll(Hip,X,Y,T),Straight));
    const float Weight=Ease(Seconds/.16f);
    for(int I=0;I<int(Model.Bones);++I){
        const auto Bone=Compose(Body,Out[I]);
        for(int K=0;K<12;++K) Out[I].M[K]=Last[I].M[K]*(1-Weight)+Bone.M[K]*Weight;
    }
}
}
