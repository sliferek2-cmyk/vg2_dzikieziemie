#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "SurvivalMentorTour.h"

// Both guides and settlers use the same leg solution and fitted avatar bind pose.
namespace SurvivalMentor {
inline void PoseWalker(UProceduralMeshComponent* Avatar,
    const TArray<FVector>& Rest,const TArray<FVector>& RestNormals,
    TArray<FVector>& Positions,TArray<FVector>& Normals,const TArray<double>& Arms,
    double Travel,double Phase,double Walk,double Lean,double Hello,double Nod){
    const double Bob=SurvivalMentor::HipDrop(Travel,Walk);
    const FQuat Spine(FVector::RightVector,.56*Lean+.012*FMath::Sin(Phase*2.7));
    const FQuat HeadTurn(FVector::RightVector,Nod+.21*Lean);
    struct Limb {FQuat Thigh,Shin,Arm,Forearm;};
    Limb Sides[2];
    for(int I=0;I<2;++I){
        const auto FootPose=SurvivalMentor::Step(Travel+I*53.);
        const double Swing=FootPose.Forward*Walk;
        const auto JointAngles=SurvivalMentor::SolveLeg(FootPose,Walk,Bob);
        const double Wave=I?Hello:0.;
        Sides[I]={FQuat(FVector::RightVector,JointAngles.Thigh),
                  FQuat(FVector::RightVector,JointAngles.Shin),
                  FQuat(FVector::RightVector,Swing/117.-Wave*.85-Lean*.26),
                  FQuat(FVector::ForwardVector,Wave*(.18+.28*FMath::Sin(Phase*8.)))*
                  FQuat(FVector::RightVector,-Wave*1.55)};
    }
    for(int I=0;I<Rest.Num();++I){
        FVector V=Rest[I], N=RestNormals[I];
        const double Side=FMath::Abs(V.Y);
        const auto& LimbPose=Sides[V.Y>0.?1:0];
        const auto Rotate=[&](const FQuat& Q,const FVector& Pivot,double Weight){
            if(Weight<=0.) return;
            const double W=FMath::Min(1.,Weight);
            V+=W*(Q.RotateVector(V-Pivot)-(V-Pivot));
            N+=W*(Q.RotateVector(N)-N);
        };
        const double ArmWeight=Arms[I];
        if(V.Z<94. && ArmWeight==0.){
            const auto Upper=LimbPose.Thigh;
            const auto Lower=LimbPose.Shin;
            // The whole boot belongs to its leg, including the outer edge and the toe.
            const FVector Hip(3,0,90),Knee(3,0,50),Ankle(3,0,10);
            Rotate(Lower.Inverse(),Ankle,(19.-V.Z)/10.);
            Rotate(Lower*Upper.Inverse(),Knee,(57.-Rest[I].Z)/15.);
            const double Hem=Rest[I].Z<72.?1.:FMath::Min(1.,Side/10.);
            Rotate(Upper,Hip,Hem*FMath::Clamp((94.-Rest[I].Z)/20.,0.,1.));
        } else if(V.Z>62.){
            Rotate(LimbPose.Forearm,FVector(-1,27,112),ArmWeight*FMath::Clamp((119.-V.Z)/12.,0.,1.));
            Rotate(LimbPose.Arm,FVector(2,0,142),ArmWeight);
            Rotate(HeadTurn,FVector(4,0,153),(Rest[I].Z-146.)/10.);
            Rotate(Spine,FVector(2,0,89),FMath::Max(ArmWeight,(Rest[I].Z-86.)/19.));
        }
        V.Z+=Bob;
        Positions[I]=V;
        Normals[I]=N;
    }
    Avatar->UpdateMeshSection(0,Positions,Normals,TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>());
}

}
