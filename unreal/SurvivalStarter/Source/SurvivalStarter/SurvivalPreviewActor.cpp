#include "SurvivalPreviewActor.h"
#include "SurvivalCharacter.h"
#include "SurvivalInventoryComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

/** Adds a locally rendered, collision-free part of the fallback mannequin. */
UStaticMeshComponent* ASurvivalPreviewActor::Part(FName Name,UStaticMesh* Mesh,const FVector& Location,const FVector& Scale)
{
    auto* C=CreateDefaultSubobject<UStaticMeshComponent>(Name);
    C->SetupAttachment(ModelRoot);
    C->SetStaticMesh(Mesh);
    C->SetRelativeLocation(Location); C->SetRelativeScale3D(Scale);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetCastShadow(false); return C;
}

/** Creates an isolated capture and a simple non-nude 3D mannequin. */
ASurvivalPreviewActor::ASurvivalPreviewActor()
{
    SetActorEnableCollision(false);
    Root=CreateDefaultSubobject<USceneComponent>(TEXT("PreviewRoot")); SetRootComponent(Root);
    ModelRoot=CreateDefaultSubobject<USceneComponent>(TEXT("ModelRoot")); ModelRoot->SetupAttachment(Root);
    Skeletal=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CurrentCharacterMesh")); Skeletal->SetupAttachment(ModelRoot);
    Skeletal->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Body.Add(Part(TEXT("Head"),Sphere.Object,FVector(0,0,162),FVector(.28,.28,.32)));
    Body.Add(Part(TEXT("Torso"),Cube.Object,FVector(0,0,104),FVector(.30,.48,.65)));
    Body.Add(Part(TEXT("LeftArm"),Cube.Object,FVector(0,-33,105),FVector(.20,.15,.57)));
    Body.Add(Part(TEXT("RightArm"),Cube.Object,FVector(0,33,105),FVector(.20,.15,.57)));
    Body.Add(Part(TEXT("LeftLeg"),Cube.Object,FVector(0,-13,36),FVector(.24,.21,.65)));
    Body.Add(Part(TEXT("RightLeg"),Cube.Object,FVector(0,13,36),FVector(.24,.21,.65)));
    // Order matches clothing slot mapping in SetClothes.
    Clothing.Add(Part(TEXT("Cap"),Sphere.Object,FVector(0,0,174),FVector(.34,.34,.14)));
    Clothing.Add(Part(TEXT("Tunic"),Cube.Object,FVector(0,0,105),FVector(.34,.52,.67)));
    Clothing.Add(Part(TEXT("LeftTrouser"),Cube.Object,FVector(0,-13,37),FVector(.27,.24,.64)));
    Clothing.Add(Part(TEXT("RightTrouser"),Cube.Object,FVector(0,13,37),FVector(.27,.24,.64)));
    Clothing.Add(Part(TEXT("LeftBoot"),Cube.Object,FVector(5,-13,10),FVector(.36,.25,.20)));
    Clothing.Add(Part(TEXT("RightBoot"),Cube.Object,FVector(5,13,10),FVector(.36,.25,.20)));
    Clothing.Add(Part(TEXT("LeftGlove"),Cube.Object,FVector(0,-33,78),FVector(.23,.18,.17)));
    Clothing.Add(Part(TEXT("RightGlove"),Cube.Object,FVector(0,33,78),FVector(.23,.18,.17)));
    // Extra preview accessories: cloak, melee, shield, axe, pickaxe and torch.
    Clothing.Add(Part(TEXT("Cloak"),Cube.Object,FVector(-19,0,89),FVector(.055,.54,1.10)));
    Clothing.Add(Part(TEXT("Club"),Cube.Object,FVector(8,43,60),FVector(.10,.10,.65)));
    Clothing.Add(Part(TEXT("Shield"),Sphere.Object,FVector(14,-38,92),FVector(.09,.42,.49)));
    Clothing.Add(Part(TEXT("AxeHandle"),Cube.Object,FVector(-20,-26,82),FVector(.06,.06,.65)));
    Clothing.Add(Part(TEXT("AxeHead"),Cube.Object,FVector(-20,-26,113),FVector(.12,.22,.11)));
    Clothing.Add(Part(TEXT("PickHandle"),Cube.Object,FVector(-20,26,82),FVector(.06,.06,.65)));
    Clothing.Add(Part(TEXT("PickHead"),Cube.Object,FVector(-20,26,113),FVector(.12,.30,.055)));
    Clothing.Add(Part(TEXT("Torch"),Cube.Object,FVector(-19,0,56),FVector(.08,.08,.42)));
    Clothing.Add(Part(TEXT("BackupWeapon"),Cube.Object,FVector(-24,17,60),FVector(.08,.08,.56)));
    for(auto& C:Clothing) C->SetVisibility(false);
    auto* Light=CreateDefaultSubobject<UPointLightComponent>(TEXT("PreviewLight"));
    Light->SetupAttachment(Root); Light->SetRelativeLocation(FVector(160,70,230)); Light->SetIntensity(2500.f); Light->SetAttenuationRadius(600.f);
    Capture=CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("PreviewCapture")); Capture->SetupAttachment(Root);
    Capture->SetRelativeLocation(FVector(300,90,110));
    Capture->SetRelativeRotation((FVector(0,0,90)-FVector(300,90,110)).Rotation());
    Capture->FOVAngle=42.f; Capture->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
    Capture->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    Capture->bCaptureEveryFrame=false; Capture->bCaptureOnMovement=false;
}

/** Allocate the render target outside editor assets; only inventory owns a preview session. */
void ASurvivalPreviewActor::BeginPlay()
{
    Super::BeginPlay();
    Target=NewObject<UTextureRenderTarget2D>(this);
    Target->ClearColor=FLinearColor(.025f,.045f,.055f,1.f);
    Target->RenderTargetFormat=RTF_RGBA8;
    Target->InitAutoFormat(320,400);
    Target->UpdateResourceImmediate(true);
    Capture->TextureTarget=Target;
    Capture->ShowOnlyActorComponents(this,false);
}

/** Show clothing geometry only for the corresponding occupied slots on the fallback. */
void ASurvivalPreviewActor::SetClothes(const USurvivalInventoryComponent& Inventory,bool bProxy)
{
    const int32 SlotForPart[]={0,1,2,2,3,3,4,4,5,6,7,8,8,9,9,10,11};
    for(int32 I=0;I<Clothing.Num();++I)
        Clothing[I]->SetVisibility(bProxy && Inventory.GetWorn(SlotForPart[I])!=ESurvivalItem::None);
    // The knife shares the melee slot, but uses smaller geometry than the club.
    Clothing[9]->SetRelativeScale3D(Inventory.GetWorn(6)==ESurvivalItem::StoneKnife ?
        FVector(.045,.065,.30) : FVector(.10,.10,.65));
    Clothing[16]->SetRelativeScale3D(Inventory.GetWorn(11)==ESurvivalItem::StoneKnife ?
        FVector(.045,.065,.30) : FVector(.08,.08,.56));
}

/** Uses the actual pawn skeletal mesh if available, otherwise shows the 3D mannequin. */
void ASurvivalPreviewActor::UpdatePreview(const ASurvivalCharacter& Character,const USurvivalInventoryComponent& Inventory)
{
    auto* Source=Character.GetMesh();
    const bool bProxy=!Source || !Source->GetSkeletalMeshAsset();
    Skeletal->SetVisibility(!bProxy);
    if(!bProxy) {
        Skeletal->SetSkeletalMeshAsset(Source->GetSkeletalMeshAsset());
        Skeletal->SetRelativeTransform(Source->GetRelativeTransform());
        Skeletal->AddRelativeLocation(FVector(0,0,90));
        for(int32 I=0;I<Source->GetNumMaterials();++I) Skeletal->SetMaterial(I,Source->GetMaterial(I));
    }
    for(auto& C:Body) C->SetVisibility(bProxy);
    SetClothes(Inventory,bProxy);
    if(Target) Capture->CaptureScene();
}

/** Rotate only the model and refresh the isolated image. */
void ASurvivalPreviewActor::RotatePreview()
{
    ModelRoot->AddLocalRotation(FRotator(0,45,0));
    if(Target) Capture->CaptureScene();
}

/** Returns the render target owned by this preview session. */
UTextureRenderTarget2D* ASurvivalPreviewActor::GetTexture() const
{
    return Target.Get();
}
