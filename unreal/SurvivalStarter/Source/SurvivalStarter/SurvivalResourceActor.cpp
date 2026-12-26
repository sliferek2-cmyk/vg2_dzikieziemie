#include "SurvivalResourceActor.h"
#include "Net/UnrealNetwork.h"
#include "SurvivalArt.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/StaticMeshComponent.h"

/** Creates a visible primitive for interaction traces. */
ASurvivalResourceActor::ASurvivalResourceActor()
{
    bReplicates=true;
    SetReplicateMovement(true);
    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ResourceMesh"));
    SetRootComponent(Mesh);
    Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    Mesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (Sphere.Succeeded()) Mesh->SetStaticMesh(Sphere.Object);
    SetActorScale3D(FVector(0.45f));
}

/** Applies the material once for authored pickups. */
void ASurvivalResourceActor::BeginPlay()
{
    Super::BeginPlay(); RefreshAppearance();
}

/** Matches item family to natural materials without changing resource values. */
void ASurvivalResourceActor::RefreshAppearance()
{
    const ESurvivalItem Type=ItemType==ESurvivalItem::None
        ? (WaterRestore>0.f && FoodRestore<=0.f?ESurvivalItem::Water:ESurvivalItem::Food) : ItemType;
    const TCHAR* Surface=TEXT("Timber");
    switch(Type) {
        case ESurvivalItem::Food:Surface=TEXT("Berry");break;
        case ESurvivalItem::Water:Surface=TEXT("Water");break;
        case ESurvivalItem::Bark:case ESurvivalItem::Branch:Surface=TEXT("Bark");break;
        case ESurvivalItem::Stone:case ESurvivalItem::StoneAxe:case ESurvivalItem::StonePickaxe:case ESurvivalItem::StoneKnife:
        case ESurvivalItem::StoneHammer:case ESurvivalItem::StoneMace:case ESurvivalItem::BattleAxe:case ESurvivalItem::StoneSpear:Surface=TEXT("Stone");break;
        case ESurvivalItem::Gold:Surface=TEXT("Brass");break;
        case ESurvivalItem::Clay:Surface=TEXT("Leather");break;
        case ESurvivalItem::IronOre:Surface=TEXT("IronOre");break;
        case ESurvivalItem::CopperOre:Surface=TEXT("CopperOre");break;
        case ESurvivalItem::Boots:case ESurvivalItem::Gloves:Surface=TEXT("Leather");break;
        case ESurvivalItem::Cap:case ESurvivalItem::Tunic:case ESurvivalItem::Trousers:case ESurvivalItem::Cloak:
        case ESurvivalItem::WovenHood:case ESurvivalItem::FiberVest:case ESurvivalItem::BarkSandals:case ESurvivalItem::Sling:case ESurvivalItem::Rope:Surface=TEXT("Cloth");break;
        default:break;
    }
    SurvivalArt::Apply(*Mesh,Surface);
    // Keep the original trace volume. Only the visible parts differ in the valley.
    if(ItemType==ESurvivalItem::None || !FParse::Param(FCommandLine::Get(),TEXT("Dolina1000")) ||
       Mesh->GetAttachChildren().Num() || (Type!=ESurvivalItem::Wood && Type!=ESurvivalItem::Food && Type!=ESurvivalItem::Stone)) return;
    auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if(!Cylinder || !Mesh->GetStaticMesh()) return;
    SetActorScale3D(FVector(.45));
    Mesh->SetVisibility(false,false);
    const auto Part=[&](UStaticMesh* Shape,FVector Position,FVector Size,FRotator Angle,const TCHAR* Material){
        auto* Piece=NewObject<UStaticMeshComponent>(this);
        Piece->SetupAttachment(Mesh);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetStaticMesh(Shape);
        Piece->SetRelativeLocation(Position/.45);
        Piece->SetRelativeScale3D(Size/45.);
        Piece->SetRelativeRotation(Angle);
        if(GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("DZVista"))){
            Piece->SetCullDistance(5800.f);Piece->SetCastShadow(false);
        }
        Piece->RegisterComponent();
        SurvivalArt::Apply(*Piece,Material);
        return Piece;
    };
    if(Type==ESurvivalItem::Wood){
        for(int I=0;I<3;++I){
            const FVector P(0,I==2?0:I?9:-9,I==2?4:-11);
            const FRotator R(90,0,0);
            Part(Cylinder,P,FVector(17,17,60),R,TEXT("Bark"));
            for(int Sign:{-1,1})
                Part(Cylinder,P+FVector(Sign*30,0,0),FVector(14,14,1),R,TEXT("Timber"));
        }
    } else if(Type==ESurvivalItem::Stone){
        auto* RockPart=Part(Mesh->GetStaticMesh(),FVector::ZeroVector,FVector(47,37,35),FRotator::ZeroRotator,TEXT("Stone"));
        if(SurvivalArt::ApplyGlade(*RockPart,TEXT("GladeRock"),TEXT("Stone"))){
            const auto Q=SurvivalArt::GladeRotation();
            const auto Bounds=RockPart->GetStaticMesh()->GetBoundingBox().TransformBy(FTransform(Q));
            const double Scale=51./FMath::Max(1.,Bounds.GetSize().GetMax());
            RockPart->SetRelativeScale3D(FVector(Scale/.45));
            RockPart->SetRelativeRotation(Q);
            RockPart->SetRelativeLocation((FVector(0,0,-20-Bounds.Min.Z*Scale)-Bounds.GetCenter()*FVector(1,1,0)*Scale)/.45);
        }
    } else {
        Part(Cylinder,FVector(0,0,-10),FVector(36,36,19),FRotator::ZeroRotator,TEXT("Timber"));
        Part(Cylinder,FVector(0,0,-2),FVector(39,39,4),FRotator::ZeroRotator,TEXT("Bark"));
        for(int I=0;I<10;++I){
            const double A=I*UE_PI/3.5,Radius=I<7?12.:5.;
            Part(Mesh->GetStaticMesh(),FVector(Radius*FMath::Cos(A),Radius*FMath::Sin(A),I<7?2:9),
                 FVector(10),FRotator::ZeroRotator,TEXT("Berry"));
        }
    }
}

/** Transfers accepted units and prevents duplicate collection after depletion. */
void ASurvivalResourceActor::Collect(USurvivalInventoryComponent* Inventory)
{
    if(bCollected || !IsValid(Inventory) || Quantity<=0) return;
    const ESurvivalItem Type=ItemType==ESurvivalItem::None
        ? (WaterRestore>0.f && FoodRestore<=0.f ? ESurvivalItem::Water : ESurvivalItem::Food) : ItemType;
    const int32 Accepted=Inventory->AddItem(Type,Quantity);
    Quantity-=Accepted;
    if(Quantity<=0) { bCollected=true; Destroy(); }
}

/** Register authoritative world state. */
void ASurvivalResourceActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const {
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ASurvivalResourceActor,ItemType);
    DOREPLIFETIME(ASurvivalResourceActor,Quantity);
}
/** Refresh material after the item identifier arrives. */
void ASurvivalResourceActor::OnRepPickup(){RefreshAppearance();}
