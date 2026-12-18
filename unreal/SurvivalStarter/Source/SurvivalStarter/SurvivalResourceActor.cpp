#include "SurvivalResourceActor.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/StaticMeshComponent.h"

/** Creates a visible primitive for interaction traces. */
ASurvivalResourceActor::ASurvivalResourceActor()
{
    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ResourceMesh"));
    SetRootComponent(Mesh);
    Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    Mesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (Sphere.Succeeded()) Mesh->SetStaticMesh(Sphere.Object);
    SetActorScale3D(FVector(0.45f));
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
