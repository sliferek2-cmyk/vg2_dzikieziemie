#include "SurvivalCharacter.h"
#include "SurvivalForgeView.h"
#include "SurvivalInventoryComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"

void ASurvivalCharacter::PinToWorld(USceneComponent* Support,FVector Point,FString Place){
    if(!IsValid(Support))return;
    const auto Direction=MissileVelocity.GetSafeNormal();
    const bool Regional=SurvivalInventory::LocalBow(FiredWith);
    UMeshComponent* Model=nullptr;
    if(Regional){
        auto* Surface=NewObject<UProceduralMeshComponent>(this);
        DzForge::Archery(*Surface,0,SurvivalInventory::BowRank(FiredWith),DzForge::ArchPart::Shaft);
        Model=Surface;
    }else{
        auto* Standard=NewObject<UStaticMeshComponent>(this);
        Standard->SetStaticMesh(Missile->GetStaticMesh());
        Model=Standard;
    }
    Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Model->SetCanEverAffectNavigation(false);
    Model->SetAbsolute(false,false,true);
    Model->SetupAttachment(Support);
    Model->RegisterComponent();
    auto& Pin=WorldPins.AddDefaulted_GetRef();
    Pin.Tail=Regional?68.:26.;
    Pin.Shaft=Model;
    Pin.Place=MoveTemp(Place);
    Pin.Expires=GetWorld()->GetTimeSeconds()+60.;
    Model->SetWorldLocationAndRotation(Point-Direction*Pin.Tail,Direction.Rotation());
    Inventory->SetNotice(FString::Printf(TEXT("Strzała wbita   •   %s   •   Podejdź i naciśnij E"),*Pin.Place));
}

void ASurvivalCharacter::PruneWorldPins(){
    const double Now=GetWorld()->GetTimeSeconds();
    WorldPins.RemoveAllSwap([Now](const FWorldPin& Pin){
        auto* Shaft=Pin.Shaft.Get();
        if(!Shaft)return true;
        const auto* Support=Shaft->GetAttachParent();
        if(Now<Pin.Expires && IsValid(Support) && Support->IsVisible())return false;
        Shaft->DestroyComponent();
        return true;
    });
}

int32 ASurvivalCharacter::NearbyWorldPin()const{
    if(WorldPins.IsEmpty() || bClimbing || GetNetMode()!=NM_Standalone)return INDEX_NONE;
    int32 Best=INDEX_NONE;
    double RangeSq=FMath::Square(220.);
    const auto Here=GetActorLocation();
    const double Now=GetWorld()->GetTimeSeconds();
    FCollisionQueryParams Ray(SCENE_QUERY_STAT(WorldArrowReach),false,this);
    for(int32 I=0;I<WorldPins.Num();++I){
        const auto& Pin=WorldPins[I];
        const auto* Shaft=Pin.Shaft.Get();
        if(!Shaft || Now>=Pin.Expires || !IsValid(Shaft->GetAttachParent()) || !Shaft->GetAttachParent()->IsVisible())continue;
        const auto Tail=Shaft->GetComponentLocation();
        const auto Point=Tail+Shaft->GetForwardVector()*Pin.Tail;
        const double DistanceSq=FVector::DistSquared(Here,Point);
        if(DistanceSq>RangeSq || GetWorld()->LineTraceTestByChannel(Here,Tail,ECC_Visibility,Ray))continue;
        Best=I;RangeSq=DistanceSq;
    }
    return Best;
}

bool ASurvivalCharacter::TakeWorldPin(int32 Index){
    if(!WorldPins.IsValidIndex(Index))return false;
    auto& Pin=WorldPins[Index];
    const auto Result=Pin.State.collect(1,[](){return FMath::RandRange(0,99);},
        [this](int Count){return Inventory->AddItem(ESurvivalItem::Branch,Count);});
    if(!Result.saved && !Result.broken){
        Inventory->SetNotice(TEXT("Plecak pełny   •   Strzała została na miejscu"));
        return true;
    }
    Inventory->SetNotice(FString::Printf(TEXT("%s   •   %s   •   zapas %d"),*Pin.Place,
        Result.saved?TEXT("Odzyskano strzałę"):TEXT("Strzała złamała się"),
        Inventory->CountItem(ESurvivalItem::Branch)));
    if(Pin.Shaft.IsValid())Pin.Shaft->DestroyComponent();
    WorldPins.RemoveAtSwap(Index);
    return true;
}
