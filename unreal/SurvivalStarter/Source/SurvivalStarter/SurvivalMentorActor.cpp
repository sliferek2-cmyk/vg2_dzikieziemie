#include "SurvivalMentorActor.h"
#include "SurvivalArt.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "SurvivalMentorModel.h"
#include "SurvivalAvatarView.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

/** Keep the original interaction volumes independent of character detail. */
ASurvivalMentorActor::ASurvivalMentorActor()
{
    bReplicates=true;
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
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
    Avatar=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("MentorAvatar"));
    Avatar->SetupAttachment(Root);
    Avatar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Avatar->SetGenerateOverlapEvents(false);
    Avatar->SetCanEverAffectNavigation(false);
}

void ASurvivalMentorActor::BeginPlay()
{
    Super::BeginPlay();
    if(GetNetMode()==NM_DedicatedServer) return;
    if(!SurvivalAvatar::Rebuild(*Avatar,SurvivalMentor::Appearance(),SurvivalMentor::RestPose)){
        SurvivalArt::Apply(*Body,TEXT("Cloth"));
        SurvivalArt::Apply(*Head,TEXT("Leather"));
        UE_LOG(LogTemp,Warning,TEXT("DZMentor fallback: AvatarV1 unavailable"));
        return;
    }
    for(auto* Target:{Body.Get(),Head.Get()}){
        Target->SetVisibility(false);
        Target->SetCastShadow(false);
    }
    SetActorTickEnabled(true);
    UE_LOG(LogTemp,Display,TEXT("DZMentor R1 sections=%d"),Avatar->GetNumSections());
}

void ASurvivalMentorActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const auto* Player=UGameplayStatics::GetPlayerPawn(this,0);
    if(!Player) return;
    const auto Offset=Player->GetActorLocation()-GetActorLocation();
    const double Range=Offset.SizeSquared2D();
    if(Range<25.*25. || Range>500.*500.) return;
    const double Current=Avatar->GetComponentRotation().Yaw;
    const double Yaw=SurvivalMentor::Turn(Current,Offset.Rotation().Yaw,DeltaSeconds);
    if(!FMath::IsNearlyEqual(Current,Yaw,.05))
        Avatar->SetWorldRotation(FRotator(0,Yaw,0));
}
