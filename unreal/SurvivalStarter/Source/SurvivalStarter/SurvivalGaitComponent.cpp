#include "SurvivalGaitComponent.h"
#include "SurvivalLegIK.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Actor.h"

void USurvivalGaitComponent::SetStride(double Span, double Clearance)
{
    const FVector Here = GetOwner()->GetActorLocation();
    const FVector Delta = Here - Previous;
    Previous = Here;
    if (Span <= 0. || HalfSpan <= 0. || Delta.Size2D() > 4.*Span) {
        Phase = .25;
        Heading = FVector::ForwardVector;
    } else {
        const FVector Local = GetComponentTransform().InverseTransformVector(Delta);
        if (Local.Size2D() > .001) Heading = Local.GetSafeNormal2D();
        Phase = SurvivalLegIK::Advance(Phase, Local.Size2D(), Span);
    }
    HalfSpan = Span;
    Height = Clearance;
}

void USurvivalGaitComponent::FinalizeBoneTransform()
{
    if (HalfSpan > 0. && GetSkeletalMeshAsset() && IsVisible()) {
        // Lower the body at double support to allow extension without stretching the legs.
        const double Offset = SurvivalLegIK::Sample(Phase, false, HalfSpan, Height).Offset;
        const double Drop = Offset*Offset/150.;
        auto& Buffer = GetEditableComponentSpaceTransforms();
        for (auto& Bone : Buffer) Bone.AddToTranslation(-FVector::UpVector*Drop);
        PoseLeg(false, Drop);
        PoseLeg(true, Drop);
    }
    Super::FinalizeBoneTransform();
}

void USurvivalGaitComponent::PoseLeg(bool Right, double Drop)
{
    const int32 Hip = GetBoneIndex(FName(Right ? TEXT("thigh_r") : TEXT("thigh_l")));
    const int32 Knee = GetBoneIndex(FName(Right ? TEXT("calf_r") : TEXT("calf_l")));
    const int32 Foot = GetBoneIndex(FName(Right ? TEXT("foot_r") : TEXT("foot_l")));
    auto& Pose = GetEditableComponentSpaceTransforms();
    if (!Pose.IsValidIndex(Hip) || !Pose.IsValidIndex(Knee) || !Pose.IsValidIndex(Foot)) return;
    const auto& Ref = GetSkeletalMeshAsset()->GetRefSkeleton();
    if (Ref.GetParentIndex(Foot)!=Knee || Ref.GetParentIndex(Knee)!=Hip) return;

    const FVector A = Pose[Hip].GetLocation(), B = Pose[Knee].GetLocation(), C = Pose[Foot].GetLocation();
    const auto Step = SurvivalLegIK::Sample(Phase, Right, HalfSpan, Height);
    const FVector Ray = C + Heading*Step.Offset + FVector::UpVector*(Step.Lift+Drop) - A;
    const auto Link = SurvivalLegIK::Solve((B-A).Size(), (C-B).Size(), Ray.Size());
    if (Link.Reach <= 0. || Ray.IsNearlyZero()) return;
    const FVector Axis = Ray.GetSafeNormal();
    const FVector Pole = FVector::VectorPlaneProject(FVector::ForwardVector, Axis).GetSafeNormal();
    if (Pole.IsNearlyZero()) return;
    const FVector Joint = A + Axis*Link.Along + Pole*Link.Bend;
    const FVector End = A + Axis*Link.Reach;
    Pose[Hip].SetRotation((FQuat::FindBetweenVectors(B-A, Joint-A)*Pose[Hip].GetRotation()).GetNormalized());
    Pose[Knee].SetRotation((FQuat::FindBetweenVectors(C-B, End-Joint)*Pose[Knee].GetRotation()).GetNormalized());
    Pose[Knee].SetLocation(Joint);
    for (int32 Index = Foot; Index < Pose.Num() && Index < Ref.GetNum(); ++Index) {
        if (Index == Foot || Ref.BoneIsChildOf(Index, Foot)) Pose[Index].AddToTranslation(End-C);
    }
}
