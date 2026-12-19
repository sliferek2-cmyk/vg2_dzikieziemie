#include "SurvivalMineLadder.h"
#include "Components/SceneComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/ScopedMovementUpdate.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"

/** No collision on the anchor, no ticking or replicated state. */
ASurvivalMineLadder::ASurvivalMineLadder()
{
    Anchor=CreateDefaultSubobject<USceneComponent>(TEXT("Anchor"));SetRootComponent(Anchor);
    PrimaryActorTick.bCanEverTick=false;
}
/** Reject LAN and transformed/scaled anchors with unknown clearances. */
bool ASurvivalMineLadder::Usable(const ACharacter& Pawn) const
{
    const FRotator R=GetActorRotation();
    const auto* Capsule=Pawn.GetCapsuleComponent();
    return GetWorld()&&GetNetMode()==NM_Standalone&&Pawn.HasAuthority()&&Capsule&&
        Capsule->GetScaledCapsuleRadius()<=48&&Capsule->GetScaledCapsuleHalfHeight()<=105&&
        GetActorScale3D().Equals(FVector::OneVector,.001)&&FMath::Abs(R.Pitch)<.01&&FMath::Abs(R.Roll)<.01;
}
/** Check entry from a grounded east landing, never from empty space or the lift. */
bool ASurvivalMineLadder::CanMount(const ACharacter& Pawn) const
{
    if(!Usable(Pawn))return false;
    const auto P=GetActorTransform().InverseTransformPosition(Pawn.GetActorLocation());
    return DzLadder::CanMount(P.X,P.Y,P.Z-Pawn.GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),
        Pawn.GetCharacterMovement()->IsMovingOnGround(),!Pawn.bIsCrouched,ShaftHeight());
}
/** Align the capsule 5 cm above a local finished floor. */
FVector ASurvivalMineLadder::Center(const ACharacter& Pawn,double X,double Z) const
{
    return GetActorTransform().TransformPosition(FVector(X,0,Z+DzLadder::FootGap+Pawn.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
}
/** Use the actual pawn capsule profile rather than assuming a ray has enough clearance. */
bool ASurvivalMineLadder::ClearPath(const ACharacter& Pawn,const FVector& End) const
{
    FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(MineLadderPath),false,&Pawn);
    const auto* C=Pawn.GetCapsuleComponent();
    return !GetWorld()->SweepSingleByProfile(Hit,Pawn.GetActorLocation(),End,C->GetComponentQuat(),
        C->GetCollisionProfileName(),FCollisionShape::MakeCapsule(C->GetScaledCapsuleRadius(),C->GetScaledCapsuleHalfHeight()),Params);
}
/** Sweep, never teleport through a wall; require the entire destination. */
bool ASurvivalMineLadder::MoveExact(ACharacter& Pawn,const FVector& End) const
{
    if(!ClearPath(Pawn,End))return false;
    FScopedMovementUpdate Scope(Pawn.GetRootComponent(),EScopedUpdate::DeferredUpdates);
    FHitResult Hit;Pawn.SetActorLocation(End,true,&Hit,ETeleportType::None);
    if(Hit.bBlockingHit||!Pawn.GetActorLocation().Equals(End,.1)){Scope.RevertMove();return false;}
    return true;
}
/** Require a walkable surface underneath the east landing before leaving the climb. */
bool ASurvivalMineLadder::Supported(const ACharacter& Pawn,const FVector& End) const
{
    const double Half=Pawn.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(MineLadderFloor),false,&Pawn);
    const FVector Feet=End-FVector(0,0,Half);
    return GetWorld()->LineTraceSingleByProfile(Hit,Feet+FVector(0,0,2),Feet-FVector(0,0,15),
        Pawn.GetCapsuleComponent()->GetCollisionProfileName(),Params)&&Pawn.GetCharacterMovement()->IsWalkable(Hit);
}
/** Entry moves only after checking capsule clearance and landing support. */
bool ASurvivalMineLadder::TryMount(ACharacter& Pawn,DzLadder::State& State) const
{
    if(!CanMount(Pawn))return false;
    const FVector Original=Pawn.GetActorLocation();
    const FVector P=GetActorTransform().InverseTransformPosition(Original);
    const int Dock=DzLadder::Dock(P.Z-Pawn.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-DzLadder::FootGap,ShaftHeight());
    if(!State.Begin(Dock,ShaftHeight()))return false;
    const FVector Entry=Center(Pawn,150,State.Pos),Target=Center(Pawn,0,State.Pos);
    if(!Supported(Pawn,Entry))return false;
    {
        FScopedMovementUpdate Scope(Pawn.GetRootComponent(),EScopedUpdate::DeferredUpdates);
        if(!MoveExact(Pawn,Entry)||!MoveExact(Pawn,Target)){Scope.RevertMove();return false;}
    }
    auto* Move=Pawn.GetCharacterMovement();
    Move->StopMovementImmediately();Pawn.ConsumeMovementInputVector();Pawn.StopJumping();
    Move->SetMovementMode(MOVE_Flying);
    Pawn.SetActorRotation(GetActorRotation()+FRotator(0,-90,0));
    return true;
}
/** Advance vertically only; record actual capsule position if sweep hits a blocker. */
bool ASurvivalMineLadder::Step(ACharacter& Pawn,DzLadder::State& State,double Axis,double Seconds) const
{
    if(!Usable(Pawn)||State.MaxHeight!=ShaftHeight()||Pawn.GetCharacterMovement()->MovementMode!=MOVE_Flying)return false;
    const double Half=Pawn.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FVector Before=GetActorTransform().InverseTransformPosition(Pawn.GetActorLocation());
    if(FMath::Abs(Before.X)>.5||FMath::Abs(Before.Y)>.5||FMath::Abs(Before.Z-Half-DzLadder::FootGap-State.Pos)>.5)return false;
    const double Desired=State.Advance(Axis,Seconds);
    if(FMath::Abs(Desired-State.Pos)<.001)return true;
    FHitResult Hit;Pawn.SetActorLocation(Center(Pawn,0,Desired),true,&Hit,ETeleportType::None);
    const double Actual=GetActorTransform().InverseTransformPosition(Pawn.GetActorLocation()).Z-Half-DzLadder::FootGap;
    return State.Confirm(Desired,Actual);
}
/** Exit only on a real landing; blocked path leaves flying mode unchanged. */
bool ASurvivalMineLadder::TryExit(ACharacter& Pawn,const DzLadder::State& State) const
{
    if(!Usable(Pawn)||State.MaxHeight!=ShaftHeight()||Pawn.GetCharacterMovement()->MovementMode!=MOVE_Flying)return false;
    const int Dock=DzLadder::Dock(State.Pos,State.MaxHeight);
    if(Dock<0||FMath::Abs(State.Pos-Dock*DzLadder::Spacing)>.5)return false;
    const FVector Target=Center(Pawn,150,Dock*DzLadder::Spacing);
    if(!Supported(Pawn,Target)||!MoveExact(Pawn,Target))return false;
    Pawn.GetCharacterMovement()->StopMovementImmediately();
    Pawn.GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    return true;
}
