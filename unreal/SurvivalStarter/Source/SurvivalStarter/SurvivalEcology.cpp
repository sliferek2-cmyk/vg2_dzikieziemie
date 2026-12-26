#include "SurvivalEcology.h"
#include "SurvivalPatrol100.h"
#include "SurvivalCharacter.h"
#include "SurvivalBrood.h"
#include "SurvivalClimateDirector.h"
#include "SurvivalSceneryActor.h"
#include "SurvivalValleyModel.h"
#include "SurvivalArt.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

/** Keep the feet on the generated terrain even on the steep side of a ridge. */
FVector ASurvivalCharacter::WildSite(DzEco::Point Point)const
{
    return Valley->ValleyOrigin+FVector(Point.x,Point.y,DzValley::SurfaceZ(Point.x,Point.y));
}

/** Broken stone circles leave entrances facing the adjacent hunting ground. */
void ASurvivalCharacter::CreateDens()
{
    auto* Rock=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if(!Rock)return;
    DenStones=NewObject<UInstancedStaticMeshComponent>(this);
    DenStones->SetStaticMesh(Rock);
    DenStones->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    DenStones->SetCanEverAffectNavigation(false);
    DenStones->SetCullDistances(7500,10000);
    DenStones->RegisterComponent();
    SurvivalArt::Apply(*DenStones,TEXT("Stone"));
    for(const auto& Den:Wildlife->dens){
        if(!Den.count || (Den.patrol>=0 && Den.patrol!=4))continue;
        for(int32 J=2;J<15;++J){
            const float Angle=J*.39269908f+(Den.nocturnal?0.f:PI);
            const auto Place=Den.home+DzEco::Point{FMath::Cos(Angle),FMath::Sin(Angle)}*315.f;
            const double Height=(J%3==0?1.38:.58)*(Den.nocturnal?1.22:.94);
            const FTransform Stone(FRotator(14,FMath::RadiansToDegrees(Angle),7),
                WildSite(Place)+FVector(0,0,Height*19),FVector(.85,1.4,Height));
            DenStones->AddInstance(Stone,true);
        }
    }
}

/** Only instantiate a full rig when the player is close enough to observe it. */
ASurvivalBrood* ASurvivalCharacter::CreateWildActor(int32 Index)
{
    const auto& Animal=Wildlife->animals[Index];
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const FVector Site=WildSite(Animal.pos)+FVector(0,0,61);
    auto* Actor=GetWorld()->SpawnActor<ASurvivalBrood>(ASurvivalBrood::StaticClass(),Site,FRotator::ZeroRotator,Params);
    if(!Actor)return nullptr;
    const auto& Habitat=Wildlife->dens[Index/DzEco::Slots];
    const int32 Variant=DzPatrol::Pick(Habitat.biome,Habitat.patrol,Index%DzEco::Slots);
    if(!Actor->Configure(Animal.brain.Id,Variant)){Actor->Destroy();return nullptr;}
    Actor->GetCharacterMovement()->DisableMovement();
    Actor->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Actor->Brain=Animal.brain;
    WildActors[Index]=Actor;
    return Actor;
}

/** Claim the initiating animal first, then up to two visible den mates within 18 metres. */
void ASurvivalCharacter::EngageWild(int32 Index)
{
    if(!Wildlife || DuelTarget.IsValid() || WildGroup.count)return;
    const int32 Base=Index/DzEco::Slots*DzEco::Slots;
    for(int32 N=0;N<DzEco::Slots;N++){
        const int32 I=Base+(Index+N)%DzEco::Slots;
        if(N && !WildGroup.count)return;
        auto& Animal=Wildlife->animals[I];
        if(!Wildlife->ready(I) || Animal.prey>=0)continue;
        if(N && FVector::Dist2D(GetActorLocation(),WildSite(Animal.pos))>1800.)continue;
        auto* Actor=WildActors[I].Get();
        if(!Actor && N)Actor=CreateWildActor(I);
        if(!Actor || !MonsterVisible(Actor) || !WildGroup.join(*Wildlife,I))continue;
        Actor->Brain=Animal.brain;
        Actor->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Actor->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        if(!N){WildDuel=I;DuelTarget=Actor;}
    }
    if(!WildGroup.count)return;
    DuelFeedback={};Attack={};Guarding=false;GuardTime=0;
}

/** Save a single combatant back into the abstract simulation. A defeated body belongs to ragdoll. */
void ASurvivalCharacter::ReleaseMember(int32 Index,bool Killed)
{
    const int32 Slot=WildGroup.find(Index);
    if(Slot<0)return;
    if(Index>=DzEco::Population){
        if(!Killed && WildActors[Index].IsValid())WildActors[Index]->Destroy();
        WildActors[Index].Reset();
        WildGroup.ids[Slot]=-1;
        if(WildGroup.active==Slot){WildGroup.active=-1;WildGroup.pause=.55f;}
        if(--WildGroup.count==0)WildGroup={};
        if(WildDuel==Index)WildDuel=INDEX_NONE;
        return;
    }
    if(!Wildlife)return;
    auto& Animal=Wildlife->animals[Index];
    if(auto* Actor=WildActors[Index].Get()){
        Animal.brain=Actor->Brain;
        if(Valley.IsValid()){
            const FVector Local=Actor->GetActorLocation()-Valley->ValleyOrigin;
            Animal.pos={float(Local.X),float(Local.Y)};
        }
        if(!Killed)Actor->Destroy();
    }
    WildGroup.leave(*Wildlife,Index,Killed);
    WildActors[Index].Reset();
    if(WildDuel==Index)WildDuel=INDEX_NONE;
}

/** On escape release the whole party. Killing releases only the focused slot. */
void ASurvivalCharacter::LeaveWild(bool Killed)
{
    if(!WildGroup.count)return;
    if(Killed){ReleaseMember(WildDuel,true);return;}
    for(int32 I:WildGroup.ids)if(I>=0)ReleaseMember(I,false);
    DuelTarget.Reset();
}

/** Transfer aim to a struck member even when an arrow crosses the original line of sight. */
bool ASurvivalCharacter::FocusWild(AActor* Target)
{
    if(!Target)return false;
    for(int32 I:WildGroup.ids)if(I>=0 && WildActors[I].Get()==Target){
        WildDuel=I;DuelTarget=WildActors[I];return true;
    }
    return false;
}

/** Only the reserved actors are considered, never a world scan. */
DzPack::View ASurvivalCharacter::PackView() const
{
    DzPack::View Result{};
    for(int32 S=0;S<DzEco::Slots;S++){
        int32 I=WildGroup.ids[S];if(I<0)continue;
        auto* Actor=WildActors[I].Get();if(!Actor)continue;
        const FVector Delta=Actor->GetActorLocation()-GetActorLocation();
        const auto& B=Actor->Brain;
        Result[S]={float(Delta.Size()),float(FVector::DotProduct(Delta.GetSafeNormal(),GetControlRotation().Vector())),
            MonsterVisible(Actor),B.Delay<=0 && !B.Stunned && B.Health>0,
            B.Telegraph || Actor->GuardRead.phase!=DzGuard::Phase::Ready};
    }
    return Result;
}

/** A missing or distant member cannot end a fight against the others. */
void ASurvivalCharacter::RefreshPack()
{
    if(!WildGroup.count)return;
    for(int32 I:WildGroup.ids)if(I>=0){
        auto* Actor=WildActors[I].Get();
        if(!Actor || GetDistanceTo(Actor)>4500.f)ReleaseMember(I,false);
    }
    WildDuel=WildGroup.focus(PackView(),WildDuel);
    if(WildDuel!=INDEX_NONE)DuelTarget=WildActors[WildDuel];
    else DuelTarget.Reset();
}

/** Integrate the world clock, population, visible deaths and incoming player challenges. */
void ASurvivalCharacter::TickWildlife(float Dt)
{
    if(Training || GetNetMode()!=NM_Standalone || !IsLocallyControlled() || !Valley.IsValid() ||
       !bStyleStarted || !Vitals || FParse::Param(FCommandLine::Get(),TEXT("DuelArena")))return;
    if(!Wildlife){
        Wildlife=MakeShared<DzEco::World>();
        Wildlife->seedHunts();
        WildActors.SetNum(DzEco::Population+DzEco::Slots);
        CreateDens();
    }
    RefreshPack();
    WildAccumulator+=FMath::Min(.4f,Dt);
    if(WildAccumulator>=DzEco::Step && !WildClock.IsValid()){
        for(TActorIterator<ASurvivalClimateDirector> It(GetWorld());It;++It){WildClock=*It;break;}
    }
    const float Hour=WildClock.IsValid()?WildClock->GetClimate().Hour:12.f;
    while(WildAccumulator>=DzEco::Step){
        Wildlife->tick(Hour);
        WildAccumulator-=DzEco::Step;
    }
    const FVector Local=GetActorLocation()-Valley->ValleyOrigin;
    const DzEco::Point Hero{float(Local.X),float(Local.Y)};
    int32 Candidate=INDEX_NONE;
    float Closest=1600;
    bool Spawned=false;
    for(int32 I=0;I<DzEco::Population;++I){
        if(WildGroup.find(I)>=0)continue;
        const auto& Animal=Wildlife->animals[I];
        auto* Actor=WildActors[I].Get();
        const float Gap=DzEco::distance(Animal.pos,Hero);
        if(!Animal.live() || Gap>3200){
            if(Actor){
                if(!Animal.live())Actor->Defeat(FVector(Animal.impact.x,Animal.impact.y,0),25);
                else Actor->Destroy();
                WildActors[I].Reset();
            }
            continue;
        }
        if(!Actor && !Spawned && Gap<2750){
            Actor=CreateWildActor(I);Spawned=true;
        }
        if(!Actor)continue;
        const FVector Goal=WildSite(Animal.pos)+FVector(0,0,Actor->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
        const auto Facing=FVector(Animal.heading.x,Animal.heading.y,0).Rotation();
        Actor->SetActorLocationAndRotation(FMath::VInterpTo(Actor->GetActorLocation(),Goal,Dt,13.f),
            FMath::RInterpTo(Actor->GetActorRotation(),Facing,Dt,10.f));
        Actor->Brain=Animal.brain;
        Actor->PoseLegs(Dt,Animal.stride);
        const auto& PackDen=Wildlife->dens[I/DzEco::Slots];
        const bool Hunting=PackDen.patrol>=0 || PackDen.nocturnal==DzEco::night(Hour);
        if(Gap<Closest && Gap<(Hunting?1550.f:550.f) && Animal.rest<=0 &&
            Animal.state!=DzEco::Mode::Flee && Animal.prey<0){
            Candidate=I;Closest=Gap;
        }
    }
    if(Candidate!=INDEX_NONE && !DuelTarget.IsValid() && Vitals->GetVitals().Health>0 &&
       !bClimbing && !bBuildMode && !MenuVisible && !bInventoryOpen && MissileLife<=0 &&
       Attack.Mode==DzCombat::Phase::Idle)EngageWild(Candidate);
}

/** Keep transient population actors out of saves and subsequent maps. */
void ASurvivalCharacter::ClearWildlife()
{
    for(auto& Ref:WildActors)if(Ref.IsValid())Ref->Destroy();
    if(WildGroup.count)DuelTarget.Reset();
    WildGroup={};WildActors.Reset();Wildlife.Reset();WildDuel=INDEX_NONE;
    if(DenStones){DenStones->DestroyComponent();DenStones=nullptr;}
}
