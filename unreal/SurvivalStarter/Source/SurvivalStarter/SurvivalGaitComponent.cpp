#include "SurvivalGaitComponent.h"
#include "SurvivalLegIK.h"
#include "SurvivalCreatureGait.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Actor.h"

void USurvivalGaitComponent::SetStride(double Span, double Clearance, double Lean, double Elbow)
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
        Phase = SurvivalCreatureGait::Advance(Phase, Local.Size2D(), Span, SurvivalCreatureGait::Biped.Stance);
    }
    HalfSpan = Span;
    Height = Clearance;
    ChestLean = Lean;
    ElbowBias = Elbow;
}

void USurvivalGaitComponent::FinalizeBoneTransform()
{
    if (HalfSpan > 0. && GetSkeletalMeshAsset() && IsVisible()) {
        // Lower the body at double support to allow extension without stretching the legs.
        const double Offset = SurvivalCreatureGait::Target(SurvivalCreatureGait::Biped, 0, Phase, HalfSpan, Height).Offset;
        const double Drop = Offset*Offset/150.;
        auto& Buffer = GetEditableComponentSpaceTransforms();
        for (auto& Bone : Buffer) Bone.AddToTranslation(-FVector::UpVector*Drop);
        PoseLeg(false, Drop);
        PoseLeg(true, Drop);
        if (ElbowBias > 0.) PoseUpperBody(Offset);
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
    const auto Step = SurvivalCreatureGait::Target(SurvivalCreatureGait::Biped, Right ? 1 : 0, Phase, HalfSpan, Height);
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

/** Rotate an entire branch around its joint, preserving local offsets and finger poses. */
void USurvivalGaitComponent::RotateBranch(int32 Joint, const FQuat& Rotation)
{
    auto& Pose = GetEditableComponentSpaceTransforms();
    const auto& Ref = GetSkeletalMeshAsset()->GetRefSkeleton();
    const FVector Pivot = Pose[Joint].GetLocation();
    for (int32 I=Joint; I<Pose.Num() && I<Ref.GetNum(); ++I) {
        if (I != Joint && !Ref.BoneIsChildOf(I, Joint)) continue;
        Pose[I].SetLocation(Pivot + Rotation.RotateVector(Pose[I].GetLocation()-Pivot));
        Pose[I].SetRotation((Rotation * Pose[I].GetRotation()).GetNormalized());
    }
}

/** Align the current link to a component-space direction after its parent has moved. */
void USurvivalGaitComponent::AimLink(int32 Joint, int32 Child, const FVector& Target)
{
    const auto& Pose = GetEditableComponentSpaceTransforms();
    const FVector Link = Pose[Child].GetLocation()-Pose[Joint].GetLocation();
    if (!Link.IsNearlyZero()) RotateBranch(Joint, FQuat::FindBetweenVectors(Link,Target));
}

/** Apply the R1 preview in Unreal coordinates (+X forward, +Y right, +Z up). */
void USurvivalGaitComponent::PoseUpperBody(double Offset)
{
    const FName Names[] = {TEXT("spine_03"), TEXT("upperarm_l"), TEXT("lowerarm_l"),
        TEXT("hand_l"), TEXT("upperarm_r"), TEXT("lowerarm_r"), TEXT("hand_r")};
    int32 Bones[UE_ARRAY_COUNT(Names)];
    const auto& Pose = GetEditableComponentSpaceTransforms();
    for (int32 I=0; I<static_cast<int32>(UE_ARRAY_COUNT(Names)); ++I) {
        Bones[I] = GetBoneIndex(Names[I]);
        if (!Pose.IsValidIndex(Bones[I])) return;
    }
    const auto Motion = SurvivalLegIK::CounterSwing(Offset,Heading.X,ChestLean,ElbowBias);
    RotateBranch(Bones[0],FQuat(FVector::UpVector,Motion.Twist) * FQuat(FVector::RightVector,Motion.Lean));
    AimLink(Bones[1],Bones[2],FVector(Motion.LeftArm,-.29,-1.));
    AimLink(Bones[2],Bones[3],FVector(Motion.LeftForearm,-.06,-.78));
    AimLink(Bones[4],Bones[5],FVector(Motion.RightArm,.29,-1.));
    AimLink(Bones[5],Bones[6],FVector(Motion.RightForearm,.06,-.78));
}
