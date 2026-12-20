#include "SurvivalResourceActor.h"
#include "Net/UnrealNetwork.h"
#include "SurvivalArt.h"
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
