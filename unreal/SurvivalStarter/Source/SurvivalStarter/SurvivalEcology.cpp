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
    if(!Actor->Configure(Animal.brain.Id)){Actor->Destroy();return nullptr;}
    Actor->GetCharacterMovement()->DisableMovement();
    Actor->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Actor->Brain=Animal.brain;
    WildActors[Index]=Actor;
    return Actor;
}

/** One active player opponent, without awarding loot for AI-on-AI kills. */
void ASurvivalCharacter::EngageWild(int32 Index)
{
    auto* Actor=WildActors[Index].Get();
    if(!Actor || DuelTarget.IsValid())return;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(WildSight),false,this);
    Query.AddIgnoredActor(Actor);
    if(GetWorld()->LineTraceTestByChannel(GetActorLocation(),Actor->GetActorLocation(),ECC_Visibility,Query))return;
    if(!Wildlife->claim(Index))return;
    WildDuel=Index;
    DuelTarget=Actor;
    Actor->Brain=Wildlife->animals[Index].brain;
    Actor->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Actor->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    DuelFeedback={};
    Attack={};Guarding=false;GuardTime=0;
}

/** On escape the abstract slot resumes its walk home; the duel actor is disposed by TickDuel. */
void ASurvivalCharacter::LeaveWild(bool Killed)
{
    if(!Wildlife || WildDuel==INDEX_NONE)return;
    auto& Animal=Wildlife->animals[WildDuel];
    if(DuelTarget.IsValid()){
        Animal.brain=DuelTarget->Brain;
        const FVector Local=DuelTarget->GetActorLocation()-Valley->ValleyOrigin;
        Animal.pos={float(Local.X),float(Local.Y)};
    }
    if(Killed)Wildlife->die(WildDuel,{});
    else Wildlife->release(WildDuel);
    WildActors[WildDuel].Reset();
    WildDuel=INDEX_NONE;
}

/** Integrate the world clock, population, visible deaths and incoming player challenges. */
void ASurvivalCharacter::TickWildlife(float Dt)
{
    if(Training || GetNetMode()!=NM_Standalone || !IsLocallyControlled() || !Valley.IsValid() ||
       !bStyleStarted || !Vitals || FParse::Param(FCommandLine::Get(),TEXT("DuelArena")))return;
    if(!Wildlife){
        Wildlife=MakeShared<DzEco::World>();
        Wildlife->seed();
        WildActors.SetNum(DzEco::Population);
        CreateDens();
    }
    if(WildDuel!=INDEX_NONE && !DuelTarget.IsValid())LeaveWild(false);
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
        if(I==WildDuel)continue;
        const auto& Animal=Wildlife->animals[I];
        auto* Actor=WildActors[I].Get();
        const float Gap=DzEco::distance(Animal.pos,Hero);
        if(!Animal.live() || Gap>5200){
            if(Actor){
                if(!Animal.live())Actor->Defeat(FVector(Animal.impact.x,Animal.impact.y,0),25);
                else Actor->Destroy();
                WildActors[I].Reset();
            }
            continue;
        }
        if(!Actor && !Spawned && Gap<4700){
            Actor=CreateWildActor(I);Spawned=true;
        }
        if(!Actor)continue;
        const FVector Goal=WildSite(Animal.pos)+FVector(0,0,Actor->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
        const auto Facing=FVector(Animal.heading.x,Animal.heading.y,0).Rotation();
        Actor->SetActorLocationAndRotation(FMath::VInterpTo(Actor->GetActorLocation(),Goal,Dt,13.f),
            FMath::RInterpTo(Actor->GetActorRotation(),Facing,Dt,10.f));
        Actor->Brain=Animal.brain;
        Actor->PoseLegs(Dt,Animal.stride);
        const bool Hunting=Wildlife->dens[I/DzEco::Slots].nocturnal==DzEco::night(Hour);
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
    WildActors.Reset();Wildlife.Reset();WildDuel=INDEX_NONE;
    if(DenStones){DenStones->DestroyComponent();DenStones=nullptr;}
}
