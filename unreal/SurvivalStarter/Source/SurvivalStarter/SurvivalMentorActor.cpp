#include "SurvivalMentorActor.h"
#include "SurvivalArt.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

/** A non-hostile visible story marker built from existing engine primitives. */
ASurvivalMentorActor::ASurvivalMentorActor()
{
    bReplicates=true;
    Root=CreateDefaultSubobject<USceneComponent>(TEXT("MentorRoot"));SetRootComponent(Root);
    Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MentorBody"));
    Head=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MentorHead"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    Body->SetStaticMesh(Cylinder.Object);Head->SetStaticMesh(Sphere.Object);
    Body->SetupAttachment(Root);Head->SetupAttachment(Root);
    Body->SetRelativeLocation(FVector(0,0,65));Body->SetRelativeScale3D(FVector(.46,.46,1.30));
    Head->SetRelativeLocation(FVector(0,0,149));Head->SetRelativeScale3D(FVector(.32));
    for(auto* Mesh:{Body.Get(),Head.Get()}) {
        Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);Mesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    }
    Label=CreateDefaultSubobject<UTextRenderComponent>(TEXT("MentorName"));Label->SetupAttachment(Root);
    Label->SetRelativeLocation(FVector(0,0,190));Label->SetHorizontalAlignment(EHTA_Center);
    Label->SetWorldSize(18.f);Label->SetText(FText::FromString(TEXT("MENTOR")));
    Label->SetTextRenderColor(FColor(238,213,143));
}

/** The NPC keeps its neutral fallback geometry when generated art is unavailable. */
void ASurvivalMentorActor::BeginPlay()
{
    Super::BeginPlay();
    SurvivalArt::Apply(*Body,TEXT("Cloth"));SurvivalArt::Apply(*Head,TEXT("Leather"));
}
