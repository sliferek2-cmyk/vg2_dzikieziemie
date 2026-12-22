#include "SurvivalRuinActor.h"
#include "SurvivalRuinModel.h"
#include "SurvivalArt.h"
#include "Components/SceneComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

/** Static placed actors exist in each loaded level; no per-frame updates or replicated mutable state. */
ASurvivalRuinActor::ASurvivalRuinActor()
{
    PrimaryActorTick.bCanEverTick=false;
    RuinRoot=CreateDefaultSubobject<USceneComponent>(TEXT("RuinRoot"));
    SetRootComponent(RuinRoot);
    Stone=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Stone"));
    Timber=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Timber"));
    Caches=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Caches"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    for(auto* Mesh:{Stone.Get(),Timber.Get(),Caches.Get()})
    {
        Mesh->SetupAttachment(RuinRoot);
        if(Cube.Succeeded()) Mesh->SetStaticMesh(Cube.Object);
        Mesh->SetCollisionProfileName(TEXT("BlockAll"));
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->CanCharacterStepUpOn=ECB_Yes;
    }
}
/** Reuse the same generation path for editor movement and parameter changes. */
void ASurvivalRuinActor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);Rebuild();
}
/** Refresh material bindings and geometry in play, including cooked level loads. */
void ASurvivalRuinActor::BeginPlay()
{
    Super::BeginPlay();Rebuild();
}
/** Instance transforms are local, so actor translation/yaw move the whole kit including anchors. */
void ASurvivalRuinActor::Rebuild()
{
    for(auto* Mesh:{Stone.Get(),Timber.Get(),Caches.Get()}) Mesh->ClearInstances();
    SurvivalArt::Apply(*Stone,TEXT("Stone"));
    SurvivalArt::Apply(*Timber,TEXT("Timber"));
    SurvivalArt::Apply(*Caches,TEXT("Bark"));
    const auto L=DzRuin::Build(static_cast<DzRuin::Kind>(Variant),static_cast<unsigned>(Seed));
    for(const auto& B:L.Parts)
    {
        auto* Mesh=B.Material==DzRuin::Surface::Stone?Stone.Get():
            B.Material==DzRuin::Surface::Timber?Timber.Get():Caches.Get();
        Mesh->AddInstance(FTransform(FQuat::Identity,FVector(B.Center.X,B.Center.Y,B.Center.Z),
            FVector(B.Size.X,B.Size.Y,B.Size.Z)/100.0));
    }
}
/** Return marker locations in actor world space. */
TArray<FVector> ASurvivalRuinActor::Locations(int32 Type) const
{
    TArray<FVector> Out;
    for(const auto& A:DzRuin::Build(static_cast<DzRuin::Kind>(Variant),static_cast<unsigned>(Seed)).Anchors)
        if(static_cast<int32>(A.Type)==Type)
            Out.Add(GetActorTransform().TransformPosition(FVector(A.Position.X,A.Position.Y,A.Position.Z)));
    return Out;
}
TArray<FVector> ASurvivalRuinActor::EntranceLocations() const {return Locations(static_cast<int32>(DzRuin::AnchorType::Entrance));}
TArray<FVector> ASurvivalRuinActor::CacheLocations() const {return Locations(static_cast<int32>(DzRuin::AnchorType::Cache));}
TArray<FVector> ASurvivalRuinActor::LadderLocations() const {return Locations(static_cast<int32>(DzRuin::AnchorType::Ladder));}
TArray<FVector> ASurvivalRuinActor::ClueLocations() const {return Locations(static_cast<int32>(DzRuin::AnchorType::Clue));}
