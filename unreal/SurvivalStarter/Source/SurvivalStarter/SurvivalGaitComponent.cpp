#include "SurvivalGaitComponent.h"
#include "SurvivalJointLimits.h"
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
        LimitPose();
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
    AlignKnee(Hip,Knee,Foot);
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

/** Apply proximal constraints before distal ones; equipped upper poses remain authored. */
void USurvivalGaitComponent::LimitPose()
{
    using J = SurvivalJoints::Joint;
    const auto Apply = [this](const TCHAR* Name,const TCHAR* Child,J Rule) {
        LimitJoint(FName(Name),FName(Child),static_cast<int32>(Rule));
    };
    Apply(TEXT("pelvis"),TEXT("spine_01"),J::Pelvis);
    Apply(TEXT("thigh_l"),TEXT("calf_l"),J::Hip);
    Apply(TEXT("thigh_r"),TEXT("calf_r"),J::Hip);
    Apply(TEXT("calf_l"),TEXT("foot_l"),J::Knee);
    Apply(TEXT("calf_r"),TEXT("foot_r"),J::Knee);
    Apply(TEXT("foot_l"),TEXT("ball_l"),J::Ankle);
    Apply(TEXT("foot_r"),TEXT("ball_r"),J::Ankle);
    if (ElbowBias<=0.) return;
    Apply(TEXT("spine_01"),TEXT("spine_02"),J::Spine);
    Apply(TEXT("spine_02"),TEXT("spine_03"),J::Spine);
    Apply(TEXT("spine_03"),TEXT("neck_01"),J::Spine);
    Apply(TEXT("neck_01"),TEXT("head"),J::Neck);
    Apply(TEXT("upperarm_l"),TEXT("lowerarm_l"),J::Shoulder);
    Apply(TEXT("upperarm_r"),TEXT("lowerarm_r"),J::Shoulder);
    Apply(TEXT("lowerarm_l"),TEXT("hand_l"),J::Elbow);
    Apply(TEXT("lowerarm_r"),TEXT("hand_r"),J::Elbow);
    Apply(TEXT("hand_l"),TEXT("middle_01_l"),J::Wrist);
    Apply(TEXT("hand_r"),TEXT("middle_01_r"),J::Wrist);
}

/** Build the anatomical frame from the imported rest skeleton, independent of FBX roll. */
void USurvivalGaitComponent::LimitJoint(FName Name,FName Child,int32 Rule)
{
    const int32 Index=GetBoneIndex(Name), End=GetBoneIndex(Child);
    const auto& Ref=GetSkeletalMeshAsset()->GetRefSkeleton();
    const auto& Rest=Ref.GetRefBonePose();
    const auto& Pose=GetEditableComponentSpaceTransforms();
    if (!Pose.IsValidIndex(Index) || !Rest.IsValidIndex(End) || Ref.GetParentIndex(End)!=Index) return;
    const int32 Parent=Ref.GetParentIndex(Index);
    if (!Pose.IsValidIndex(Parent)) return;
    const auto& L=SurvivalJoints::Human[Rule];
    const FVector Shaft=Rest[End].GetTranslation().GetSafeNormal();
    if (Shaft.IsNearlyZero()) return;
    const FQuat Bind=Rest[Index].GetRotation();
    FVector Flex;
    double Neutral=0.;
    if (L.Hinge) {
        const FVector Upper=Bind.UnrotateVector(Rest[Index].GetTranslation()).GetSafeNormal();
        Flex=FVector::CrossProduct(Upper,Shaft).GetSafeNormal();
        Neutral=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Upper,Shaft),-1.,1.)));
    } else {
        FQuat Reference=Bind;
        for (int32 P=Parent; P!=INDEX_NONE; P=Ref.GetParentIndex(P))
            Reference=Rest[P].GetRotation()*Reference;
        Flex=FVector::CrossProduct(Shaft,Reference.UnrotateVector(FVector::ForwardVector)).GetSafeNormal();
    }
    if (Flex.IsNearlyZero()) return;
    const FVector Side=FVector::CrossProduct(Shaft,Flex);
    const FQuat Base=Pose[Parent].GetRotation()*Bind;
    const FQuat Current=Pose[Index].GetRotation();
    const FQuat Local=(Base.Inverse()*Current).GetNormalized();
    const FVector V(Local.X,Local.Y,Local.Z);
    const auto Q=SurvivalJoints::Constrain(L,{Local.W,V|Flex,V|Side,V|Shaft},Neutral);
    const FVector Axis=Flex*Q.X+Side*Q.Y+Shaft*Q.Z;
    const FQuat Corrected=Base*FQuat(Axis.X,Axis.Y,Axis.Z,Q.W);
    if (!Current.Equals(Corrected,1.e-7)) RotateBranch(Index,(Corrected*Current.Inverse()).GetNormalized());
}

/** Roll the thigh around its own shaft to align the imported hinge with the IK plane.
    Only the thigh frame changes. Knee, ankle and foot positions stay fixed. */
void USurvivalGaitComponent::AlignKnee(int32 Hip,int32 Knee,int32 Foot)
{
    auto& Pose=GetEditableComponentSpaceTransforms();
    const auto& Rest=GetSkeletalMeshAsset()->GetRefSkeleton().GetRefBonePose();
    const FVector Upper=(Pose[Knee].GetLocation()-Pose[Hip].GetLocation()).GetSafeNormal();
    const FVector Lower=(Pose[Foot].GetLocation()-Pose[Knee].GetLocation()).GetSafeNormal();
    const FVector BindUpper=Rest[Knee].GetTranslation().GetSafeNormal();
    const FVector BindLower=Rest[Knee].GetRotation().RotateVector(Rest[Foot].GetTranslation()).GetSafeNormal();
    const FVector Normal=FVector::CrossProduct(BindUpper,BindLower).GetSafeNormal();
    const FQuat Current=Pose[Hip].GetRotation();
    const FVector From=Current.RotateVector(Normal);
    const FVector To=FVector::CrossProduct(Upper,Lower).GetSafeNormal();
    if (From.IsNearlyZero() || To.IsNearlyZero()) return;
    const double Roll=FMath::Atan2(FVector::DotProduct(Upper,FVector::CrossProduct(From,To)),
                                   FVector::DotProduct(From,To));
    Pose[Hip].SetRotation((FQuat(Upper,Roll)*Current).GetNormalized());
}
