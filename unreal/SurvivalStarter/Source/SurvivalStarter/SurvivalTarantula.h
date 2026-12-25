#pragma once
#include "SurvivalBestiary.h"

/** Procedural death for the 35-joint Vinish.Dev Tarantula at a 210 cm span.
 * Coordinates are the converted GLB inverse-bind pivots, in actor space.
 */
namespace DzTarantula {
using DzBestiary::Matrix;
constexpr float End=1.86f;
struct Point {float X,Y,Z;};
struct Limb {int First;Point Hip,Knee,Ankle;float Tip;};
constexpr Limb Left[]={
    {8,{35.23f,-8.40f,26.06f},{63.11f,-25.83f,55.54f},{97.76f,-47.47f,27.58f},36},
    {11,{25.76f,-15.08f,26.06f},{34.89f,-43.16f,55.54f},{46.22f,-78.05f,27.58f},36},
    {14,{15.49f,-15.25f,26.06f},{7.54f,-42.98f,55.54f},{-2.34f,-77.44f,27.58f},36},
    {17,{5.77f,-8.87f,26.06f},{-22.60f,-28.00f,55.54f},{-57.85f,-51.78f,27.58f},38},
    {5,{39.65f,-6.10f,26.06f},{54.15f,-9.72f,32.16f},{69.48f,-13.54f,19.80f},23}
};
/** Bounded, zero-velocity endpoints for the staggered loss of extension. */
inline float Ease(float T){
    const float U=std::clamp(T,0.f,1.f);
    return U*U*(3.f-2.f*U);
}
/** Apply a row-major affine transform to a bind pivot. */
inline Point Apply(const Matrix& M,Point P){
    const auto* A=M.M;
    return {A[0]*P.X+A[1]*P.Y+A[2]*P.Z+A[3],A[4]*P.X+A[5]*P.Y+A[6]*P.Z+A[7],A[8]*P.X+A[9]*P.Y+A[10]*P.Z+A[11]};
}
/** Rigid rotation in the outward/vertical plane, preserving the parent joint. */
inline Matrix Hinge(Point Bind,Point World,float X,float Y,float Angle){
    const float C=std::cos(Angle),S=std::sin(Angle),D=C-1;
    Matrix R{{1+D*X*X,D*X*Y,-S*X,0,D*X*Y,1+D*Y*Y,-S*Y,0,S*X,S*Y,C,0}};
    const auto Q=Apply(R,Bind);
    R.M[3]=World.X-Q.X;R.M[7]=World.Y-Q.Y;R.M[11]=World.Z-Q.Z;
    return R;
}
/** Rotate successive segments. Solve the middle joint for clearance as the foot folds. */
inline void Fold(Matrix* Out,Limb L,int Row,bool Right,float T){
    if(Right){L.Hip.Y*=-1;L.Knee.Y*=-1;L.Ankle.Y*=-1;L.First+=15;}
    const float Phase=T-.12f-.066f*Row-(Right?.092f:0.f);
    const float Curl=Ease(Phase/.88f);
    const float Reflex=std::sin(Phase*24.f)*Ease(Phase/.10f)*(1-Ease(Phase/.55f));
    const float Twitch=std::sin((T-1.23f)*28.f)*Ease((T-1.23f)/.08f)*(1-Ease((T-1.31f)/.55f));
    const float DX=L.Knee.X-L.Hip.X,DY=L.Knee.Y-L.Hip.Y;
    const float Span=std::hypot(DX,DY),X=DX/Span,Y=DY/Span;
    const float Upper=std::hypot(Span,L.Knee.Z-L.Hip.Z);
    const float LowerSpan=std::hypot(L.Ankle.X-L.Knee.X,L.Ankle.Y-L.Knee.Y);
    const float Lower=std::hypot(LowerSpan,L.Ankle.Z-L.Knee.Z);
    const float A0=std::atan2(L.Knee.Z-L.Hip.Z,Span);
    const float B0=std::atan2(L.Ankle.Z-L.Knee.Z,LowerSpan);
    const float C0=-std::asin(std::min(1.f,(L.Ankle.Z-1.f)/L.Tip));
    const float A=A0+((Row==4?.76f:1.04f)-A0)*Curl+.125f*Reflex;
    const float C=C0+(-2.97f-C0)*Curl+.1f*Reflex+((Row==1 || Row==3)?.09f:0.f)*Twitch;
    const float TipZ=1+15*Curl+4*std::sin(3.14159265f*Curl);
    const float B=std::asin(std::clamp((TipZ-L.Hip.Z-Upper*std::sin(A)-L.Tip*std::sin(C))/Lower,-.985f,.98f));
    auto* Bone=Out+L.First;
    Bone[0]=Hinge(L.Hip,L.Hip,X,Y,A-A0);
    Bone[1]=Hinge(L.Knee,Apply(Bone[0],L.Knee),X,Y,B-B0);
    Bone[2]=Hinge(L.Ankle,Apply(Bone[1],L.Ankle),X,Y,C-C0);
}
/** Retain the last live pose at impact. Resolve independent hinges on both sides. */
inline void Pose(const Matrix* Last,Matrix* Out,float Seconds){
    const float T=std::clamp(Seconds,0.f,End);
    const Matrix Identity{{1,0,0,0,0,1,0,0,0,0,1,0}};
    for(int I=0;I<35;++I) Out[I]=Identity;
    for(int Row=0;Row<5;++Row) for(bool Right:{false,true}) Fold(Out,Left[Row],Row,Right,T);
    const float Blend=Ease(T/.16f);
    for(int I=0;I<35;++I) for(int K=0;K<12;++K)
        Out[I].M[K]=Last[I].M[K]*(1-Blend)+Out[I].M[K]*Blend;
    const float Roll=.16f*std::sin(T*10)*Ease(T/.12f)*(1-Ease(T/1.05f))+.11f*Ease(T/1.1f);
    const float Recoil=-11.f*Ease(T/.20f)+4.f*Ease((T-.2f)/.55f);
    const auto Body=Hinge({0,0,28},{Recoil,0,28},0,1,Roll);
    for(int I=0;I<35;++I){
        const auto Bone=Out[I];
        for(int R=0;R<3;++R) for(int K=0;K<4;++K){
            float Value=K==3?Body.M[R*4+3]:0.f;
            for(int J=0;J<3;++J) Value+=Body.M[R*4+J]*Bone.M[J*4+K];
            Out[I].M[R*4+K]=Value;
        }
    }
}
}
