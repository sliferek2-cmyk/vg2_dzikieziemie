#include "SurvivalSceneryActor.h"
#include "SurvivalArt.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "SurvivalClimateDirector.h"
#include "SurvivalHarvestActor.h"
#include "SurvivalBuildActor.h"
#include "Components/SceneComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "UObject/ConstructorHelpers.h"

/** Uses batched engine meshes and no interaction or navigation collision. */
ASurvivalSceneryActor::ASurvivalSceneryActor()
{
    PrimaryActorTick.bCanEverTick=true;
    Root=CreateDefaultSubobject<USceneComponent>(TEXT("SceneryRoot"));
    SetRootComponent(Root);
    Grass=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Grass"));
    Particles=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Weather"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(Cone.Succeeded()) Grass->SetStaticMesh(Cone.Object);
    else if(Cube.Succeeded()) Grass->SetStaticMesh(Cube.Object);
    if(Cube.Succeeded()) Particles->SetStaticMesh(Cube.Object);
    for(UInstancedStaticMeshComponent* Mesh : {Grass.Get(),Particles.Get()}) {
        Mesh->SetupAttachment(Root); Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false); Mesh->SetCanEverAffectNavigation(false);
    }
    Particles->SetCastShadow(false);
    Particles->SetVisibility(false);
}

/** Initializes grass and a fixed particle pool. */
void ASurvivalSceneryActor::BeginPlay()
{
    Super::BeginPlay();
    if(!SurvivalArt::Apply(*Grass,TEXT("Grass")))
        if(auto* Mat=Grass->CreateDynamicMaterialInstance(0)) Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor(.09f,.37f,.055f));
    ParticleMaterial=Particles->CreateDynamicMaterialInstance(0);
    TextureDemoGround();
    PlantGrass();
    for(int32 I=0;I<SurvivalScenery::ParticleCount;++I) Particles->AddInstance(FTransform::Identity);
}

/** Changes a template grid floor only during Play; authored terrain/materials are untouched. */
void ASurvivalSceneryActor::TextureDemoGround()
{
    if(!GetWorld()) return;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(ArtGround),false,this);
    if(auto* PC=GetWorld()->GetFirstPlayerController()) if(APawn* Pawn=PC->GetPawn()) Params.AddIgnoredActor(Pawn);
    FHitResult Floor;
    const FVector Origin=GetActorLocation();
    if(!GetWorld()->LineTraceSingleByChannel(Floor,Origin+FVector(0,0,40),Origin-FVector(0,0,500),ECC_Visibility,Params) ||
        Floor.ImpactNormal.Z<.9f || Cast<APawn>(Floor.GetActor())) return;
    auto* Mesh=Cast<UStaticMeshComponent>(Floor.GetComponent());
    if(!Mesh || Cast<ASurvivalBuildActor>(Floor.GetActor()) || Cast<ASurvivalHarvestActor>(Floor.GetActor())) return;
    for(int32 I=0;I<Mesh->GetNumMaterials();++I) {
        auto* Existing=Mesh->GetMaterial(I);
        if(!Existing) continue;
        const FString Path=Existing->GetPathName();
        if((Path.StartsWith(TEXT("/Engine/")) || Path.StartsWith(TEXT("/Game/LevelPrototyping/"))) && Path.Contains(TEXT("Grid")))
            SurvivalArt::Apply(*Mesh,TEXT("Ground"),I);
    }
}

/** Uses terrain surface tests and leaves paths through the starting area. */
void ASurvivalSceneryActor::PlantGrass()
{
    if(!GetWorld()) return;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(GrassSurface),false,this);
    for(int32 I=0;I<SurvivalScenery::GrassSamples;++I) {
        const auto P=SurvivalScenery::Grass(I);
        const FVector Site=GetActorLocation()+FVector(P.X,P.Y,0);
        FHitResult Floor;
        if(!GetWorld()->LineTraceSingleByChannel(Floor,Site+FVector(0,0,250),Site-FVector(0,0,500),ECC_Visibility,Params) || Floor.ImpactNormal.Z<.8 ||
            Cast<ASurvivalHarvestActor>(Floor.GetActor()) || Cast<ASurvivalBuildActor>(Floor.GetActor())) continue;
        for(int32 Blade=0;Blade<3;++Blade) {
            const double Height=15.+15.*SurvivalScenery::Sample(I,10+Blade);
            const FVector Location=Floor.ImpactPoint+FVector((Blade-1)*11,Blade*6,Height*.5);
            Grass->AddInstance(FTransform(FRotator(Blade*9-9,I*31.,Blade*6),Location,FVector(.045,.045,Height/100.)),true);
        }
    }
}

/** Finds the climate actor lazily, so BeginPlay ordering does not matter. */
SurvivalScenery::Effect ASurvivalSceneryActor::WeatherMode()
{
    using SurvivalScenery::Effect;
    if(!IsValid(Climate) && GetWorld()) for(TActorIterator<ASurvivalClimateDirector> It(GetWorld()); It; ++It) {Climate=*It;break;}
    if(!IsValid(Climate)) return Effect::Clear;
    const FName Weather=Climate->GetClimate().Weather;
    if(Weather==FName(TEXT("rain"))) return Effect::Rain;
    if(Weather==FName(TEXT("snow"))) return Effect::Snow;
    if(Weather==FName(TEXT("wind"))) return Effect::Wind;
    return Effect::Clear;
}

/** Changes particle color only on weather transitions. */
void ASurvivalSceneryActor::SetWeather(SurvivalScenery::Effect Mode)
{
    using SurvivalScenery::Effect;
    Current=Mode;
    Particles->SetVisibility(Mode!=Effect::Clear);
    if(Mode!=Effect::Clear && SurvivalArt::Apply(*Particles,Mode==Effect::Rain?TEXT("Rain"):Mode==Effect::Snow?TEXT("Snow"):TEXT("Wind"))) return;
    if(ParticleMaterial) ParticleMaterial->SetVectorParameterValue(TEXT("Color"),Mode==Effect::Rain?FLinearColor(.36f,.65f,.85f):
        Mode==Effect::Snow?FLinearColor::White:FLinearColor(.45f,.34f,.12f));
}

/** Animates a bounded viewer-relative particle volume without spawning per-frame actors. */
void ASurvivalSceneryActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!GetWorld()) return;
    auto* PC=GetWorld()->GetFirstPlayerController();
    APawn* Pawn=PC?PC->GetPawn():nullptr;
    if(!Pawn) return;
    const auto Mode=WeatherMode();
    if(Mode!=Current) SetWeather(Mode);
    if(Mode==SurvivalScenery::Effect::Clear) return;
    VisualTime+=FMath::Max(0.f,DeltaSeconds);
    const FVector Origin=Pawn->GetActorLocation();
    const FVector Scale=Mode==SurvivalScenery::Effect::Rain?FVector(.008,.008,.18):
        Mode==SurvivalScenery::Effect::Snow?FVector(.026):FVector(.045,.018,.008);
    for(int32 I=0;I<SurvivalScenery::ParticleCount;++I) {
        const auto P=SurvivalScenery::Particle(I,VisualTime,Mode);
        Particles->UpdateInstanceTransform(I,FTransform(FRotator(Mode==SurvivalScenery::Effect::Wind?45.:0.,0,0),
            Origin+FVector(P.X,P.Y,P.Z),Scale),true,I==SurvivalScenery::ParticleCount-1,true);
    }
}
