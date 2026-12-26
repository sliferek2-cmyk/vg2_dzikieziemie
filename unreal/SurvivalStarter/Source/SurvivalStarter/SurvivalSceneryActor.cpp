#include "SurvivalSceneryActor.h"
#include "SurvivalTreeWind.h"
#include "Scalability.h"
#include "SurvivalArt.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "SurvivalClimateDirector.h"
#include "SurvivalHarvestActor.h"
#include "SurvivalMentorActor.h"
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
    if(FParse::Param(FCommandLine::Get(),TEXT("DZLanHunt"))){bReplicates=true;bAlwaysRelevant=true;}
    Root=CreateDefaultSubobject<USceneComponent>(TEXT("SceneryRoot"));
    SetRootComponent(Root);
    Grass=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Grass"));
    Particles=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Weather"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(Cone.Succeeded()) Grass->SetStaticMesh(Cone.Object);
    else if(Cube.Succeeded()) Grass->SetStaticMesh(Cube.Object);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
    if(Plane.Succeeded()) Particles->SetStaticMesh(Plane.Object);
    else if(Cube.Succeeded()) Particles->SetStaticMesh(Cube.Object);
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
    Expanded=(GetNetMode()==NM_Standalone || FParse::Param(FCommandLine::Get(),TEXT("DZLanHunt"))) && FParse::Param(FCommandLine::Get(),TEXT("Dolina1000"));
    if(Expanded) ExtendValley(); else TextureDemoGround();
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
    if(SurvivalArt::ApplyGlade(*Grass,TEXT("GladeTuft"),TEXT("Grass"))) {
        ScatterGlade(TEXT("GladeTuft"),TEXT("Grass"),2100,0);
        ScatterGlade(TEXT("GladeFern"),TEXT("Leaves"),190,1);
        ScatterGlade(TEXT("GladePine"),TEXT("Leaves"),125,2);
        if(!Expanded) ScatterGlade(TEXT("GladeRidge"),TEXT("Ground"),16,3);
        ScatterGlade(TEXT("GladeHut"),TEXT("Timber"),3,4);
        ScatterGlade(TEXT("GladeRock"),TEXT("Stone"),45,5);
        return;
    }
    FCollisionQueryParams Params(SCENE_QUERY_STAT(GrassSurface),false,this);
    for(int32 I=0;I<SurvivalScenery::GrassSamples;++I) {
        const auto P=SurvivalScenery::Grass(I);
        const FVector Site=GetActorLocation()+FVector(P.X,P.Y,0);
        FHitResult Floor;
        if(!GetWorld()->LineTraceSingleByChannel(Floor,Site+FVector(0,0,250),Site-FVector(0,0,500),ECC_Visibility,Params) || Floor.ImpactNormal.Z<.8 ||
            Cast<ASurvivalMentorActor>(Floor.GetActor()) || Cast<ASurvivalHarvestActor>(Floor.GetActor()) || Cast<ASurvivalBuildActor>(Floor.GetActor())) continue;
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
    if(Mode==Effect::Clear) return;
    const TCHAR* Surface=Mode==Effect::Rain?TEXT("SoftRain"):Mode==Effect::Snow?TEXT("SoftSnow"):TEXT("SoftWind");
    const bool Applied=SurvivalArt::Apply(*Particles,Surface);
    if(FParse::Param(FCommandLine::Get(),TEXT("DZCheck"))){
        UE_LOG(LogTemp,Display,TEXT("PineWeather surface=%s ready=%d count=%d"),Surface,Applied,Particles->GetInstanceCount());
    }
    if(Applied) return;
    if(ParticleMaterial) Particles->SetMaterial(0,ParticleMaterial);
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
    static const bool SkipWind=FParse::Param(FCommandLine::Get(),TEXT("NoTreeIK"));
    if(Expanded && !SkipWind){
        UpdateTreeWind(Mode);
        UpdateGrassContacts(Pawn->GetActorLocation(),DeltaSeconds);
    }
    if(Mode!=Current) SetWeather(Mode);
    if(Mode==SurvivalScenery::Effect::Clear) return;
    VisualTime+=FMath::Max(0.f,DeltaSeconds);
    const FVector Origin=Pawn->GetActorLocation();
    FVector Eye; FRotator View;
    PC->GetPlayerViewPoint(Eye,View);
    const FVector Right=FRotationMatrix(View).GetUnitAxis(EAxis::Y);
    const FQuat Facing=FRotationMatrix::MakeFromZX(-View.Vector(),Right).ToQuat();
    const double Lean=Mode==SurvivalScenery::Effect::Rain?.09*Right.X:0.;
    const FQuat Pose=Facing*FQuat(FVector::UpVector,Lean);
    for(int32 I=0;I<SurvivalScenery::ParticleCount;++I) {
        const auto P=SurvivalScenery::Particle(I,VisualTime,Mode);
        const FVector Site=Origin+FVector(P.X,P.Y,P.Z);
        const auto Size=SurvivalScenery::ParticleSize(I,Mode,FVector::Dist(Eye,Site));
        const FVector Scale(Size.X*.01,Size.Y*.01,.01);
        Particles->UpdateInstanceTransform(I,FTransform(Pose,Site,Scale),true,I==SurvivalScenery::ParticleCount-1,true);
    }
}

/** One shared instance component per species. Only hills extend past the template floor. */
void ASurvivalSceneryActor::ScatterGlade(const TCHAR* Name,const TCHAR* Surface,int32 Count,int32 Band)
{
    UInstancedStaticMeshComponent* Group=Grass.Get();
    if(Band!=0 && Band!=4) {
        Group=NewObject<UInstancedStaticMeshComponent>(this);
        Group->SetupAttachment(Root);
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetCanEverAffectNavigation(false);
        if(!SurvivalArt::ApplyGlade(*Group,Name,Surface)) return;
        if(Band==2 && FParse::Param(FCommandLine::Get(),TEXT("DZCheck"))){
            UE_LOG(LogTemp,Display,TEXT("PineMesh %s slots=%d"),*Group->GetStaticMesh()->GetName(),Group->GetNumMaterials());
        }
        Group->RegisterComponent();
    }
    const FQuat Basis=SurvivalArt::GladeRotation();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(Glade),false,this);
    if(auto* PC=GetWorld()->GetFirstPlayerController()) if(APawn* Pawn=PC->GetPawn()) Query.AddIgnoredActor(Pawn);
    for(int32 I=0;I<Count;++I) {
        const int32 Seed=Band*3000+I;
        const double A=Band==3?6.2831853*I/Count:6.2831853*SurvivalScenery::Sample(Seed,41);
        const double R=Band==3?2900.:Band==2?900.+1200.*SurvivalScenery::Sample(Seed,42):
            1650.*FMath::Sqrt(SurvivalScenery::Sample(Seed,42));
        const double X=Band==4?(I==2?-1350.:1350.):R*FMath::Cos(A);
        const double Y=Band==4?(I==1?-620.:620.):R*FMath::Sin(A);
        if(Band!=4 && Band!=3 && !SurvivalScenery::OpenGround(X,Y)) continue;
        if(FParse::Param(FCommandLine::Get(),TEXT("Dom50")) && Band!=3){
            if(Band==4 && X>0) continue;
            if(Band==2 && X>200 && X<1860 && FMath::Abs(Y)<1080) continue;
            if(Band==5 && X>200 && X<1800 && FMath::Abs(Y)<680) continue;
            if(X>1100 && X<1700 && FMath::Abs(Y)<550) continue;
            if(X>500 && X<1200 && FMath::Abs(Y)<85) continue;
        }
        FVector Site=GetActorLocation()+FVector(X,Y,0);
        FHitResult Hit;
        // The scenery actor starts at capsule height. Anchor the distant ridge to the floor.
        if(Band==3) {
            const FVector Origin=GetActorLocation();
            if(GetWorld()->LineTraceSingleByChannel(Hit,Origin,Origin-FVector(0,0,600),ECC_Visibility,Query))
                Site.Z=Hit.ImpactPoint.Z;
        } else {
            if(!GetWorld()->LineTraceSingleByChannel(Hit,Site+FVector(0,0,240),Site-FVector(0,0,600),ECC_Visibility,Query)
                || Hit.ImpactNormal.Z<.85 || Cast<ASurvivalMentorActor>(Hit.GetActor()) || Cast<ASurvivalHarvestActor>(Hit.GetActor()) ||
                Cast<ASurvivalBuildActor>(Hit.GetActor()) || Cast<APawn>(Hit.GetActor())) continue;
            Site=Hit.ImpactPoint;
        }
        const double Size=Band==4?1.:.74+.66*SurvivalScenery::Sample(Seed,43);
        if(Band==5) Site.Z+=28.*Size;
        const double Yaw=Band==4?(X<0.?180.:0.):360.*SurvivalScenery::Sample(Seed,44);
        if(Band==4) BuildCabin(Site,Yaw);
        else Group->AddInstance(FTransform(FRotator(0,Yaw,0).Quaternion()*Basis,Site,FVector(Size)),true);
    }
}

/** A single imported hull would seal the doorway. Each timber section blocks independently. */
void ASurvivalSceneryActor::BuildCabin(const FVector& Site,double Yaw)
{
    UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(!Cube) return;
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    Doors.Add(Site+Facing.RotateVector(FVector(-260,0,0)));
    for(const auto& Part : SurvivalScenery::Cabin) {
        UStaticMeshComponent* Beam=NewObject<UStaticMeshComponent>(this);
        Beam->SetupAttachment(Root);
        Beam->SetStaticMesh(Cube);
        Beam->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        Beam->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
        Beam->CanCharacterStepUpOn=ECB_No;
        Beam->SetGenerateOverlapEvents(false);
        Beam->SetCanEverAffectNavigation(false);
        const FVector Center=Site+Facing.RotateVector(FVector(Part.X,Part.Y,Part.Z));
        const FQuat Pose=Facing*FRotator(0,0,Part.Roll).Quaternion();
        Beam->SetWorldTransform(FTransform(Pose,Center,FVector(Part.HX,Part.HY,Part.HZ)/50.));
        SurvivalArt::Apply(*Beam,Part.Roll==0.?TEXT("Timber"):TEXT("Bark"));
        Beam->RegisterComponent();
    }
}

/** Ignore entrances on different floors. */
float ASurvivalSceneryActor::DoorDistance(const FVector& Location) const
{
    double Nearest=10000.;
    for(const FVector& Door : Doors)
        if(FMath::Abs(Location.Z-Door.Z)<235.) Nearest=FMath::Min(Nearest,FVector::Dist2D(Location,Door));
    return static_cast<float>(Nearest);
}

/** One write per component, never per instance. Bark and needles use the same local tip. */
static bool SetPlantWind(UStaticMeshComponent* Part,const FVector& Tip,float Gust,float Radius)
{
    if(!IsValid(Part) || !Part->GetStaticMesh()) return false;
    const auto MeshName=Part->GetStaticMesh()->GetFName();
    const bool Pine=MeshName==TEXT("SM_GladePine82");
    if(!Pine && MeshName!=TEXT("SM_GladeTuft")) return false;
    const FVector End=Pine?Tip:Tip.GetSafeNormal()*36.;
    Part->SetCustomPrimitiveDataFloat(DzTreeWind::Strength,Gust);
    Part->SetCustomPrimitiveDataFloat(DzTreeWind::DetailRadius,Radius);
    Part->SetCustomPrimitiveDataFloat(DzTreeWind::TipX,static_cast<float>(End.X));
    Part->SetCustomPrimitiveDataFloat(DzTreeWind::TipY,static_cast<float>(End.Y));
    Part->SetCustomPrimitiveDataFloat(DzTreeWind::TipZ,static_cast<float>(End.Z));
    Part->SetBoundsScale(1.15f);
    return Pine;
}

/** All harvest sites and both scenery groups exist by the first valley tick. */
void ASurvivalSceneryActor::UpdateTreeWind(SurvivalScenery::Effect Mode)
{
    const int32 Quality=Scalability::GetQualityLevels().FoliageQuality;
    if(LastWindQuality==Quality && Mode==Current) return;
    LastWindQuality=Quality;
    const float Gust=DzTreeWind::Gust(Mode), Radius=DzTreeWind::Radius(Quality);
    // PineGeometry.py places the terminal ring 426 cm above the pivot.
    const FVector Tip=SurvivalArt::GladeRotation().UnrotateVector(FVector(0,0,426));
    int32 Groups=0, Crowns=0;
    TInlineComponentArray<UStaticMeshComponent*> Parts(this);
    MeadowGroups.Reset();
    for(auto* Part:Parts){
        auto* Batch=Cast<UInstancedStaticMeshComponent>(Part);
        if(Batch && Batch->GetStaticMesh() && Batch->GetStaticMesh()->GetFName()==TEXT("SM_GladeTuft")){
            MeadowGroups.Add(Batch);
            const int32 Cull=DzTreeWind::GrassCull(Quality);
            Batch->SetCullDistances(Cull*4/5,Cull);
            SetPlantWind(Batch,Tip,Gust,DzTreeWind::GrassRadius(Quality));
        } else if(SetPlantWind(Part,Tip,Gust,Radius)) ++Groups;
    }
    for(TActorIterator<ASurvivalHarvestActor> It(GetWorld());It;++It){
        if(It->bRock) continue;
        TInlineComponentArray<UStaticMeshComponent*> Tree(*It);
        for(auto* Part:Tree) if(SetPlantWind(Part,Tip,Gust,Radius)) ++Crowns;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("DZCheck"))){
        UE_LOG(LogTemp,Display,TEXT("TreeIK groups=%d crowns=%d quality=%d radius=%.0f gust=%.3f"),Groups,Crowns,Quality,Radius,Gust);
    }
}


/** Use a fixed history per actor, without scanning or ticking individual tufts. */
void ASurvivalSceneryActor::UpdateGrassContacts(const FVector& Player,float DeltaSeconds)
{
    ContactDelay-=DeltaSeconds;
    if(ContactDelay>0.f || MeadowGroups.IsEmpty()) return;
    ContactDelay=.1f;
    const FVector Missing(0.,0.,-10000000.);
    FVector Other=Missing;
    double Best=1000.*1000.;
    const APawn* Local=GetWorld()->GetFirstPlayerController()->GetPawn();
    for(TActorIterator<APawn> It(GetWorld());It;++It){
        if(*It==Local || It->IsHidden()) continue;
        const double D=FVector::DistSquared(Player,It->GetActorLocation());
        if(D<Best){ Best=D; Other=It->GetActorLocation(); }
    }
    if(!HasFootprints){
        for(auto& Point:Footprints) Point=Missing;
        HasFootprints=true;
    }
    DzTreeWind::AdvanceTrail(Footprints,Player,Other);
    for(const auto& Weak:MeadowGroups){
        if(auto* Batch=Weak.Get()){
            for(int32 I=0;I<8;++I){
                for(int32 J=0;J<3;++J) Batch->SetCustomPrimitiveDataFloat(
                    DzTreeWind::ContactStart+3*I+J,static_cast<float>(Footprints[I][J]));
            }
        }
    }
}
