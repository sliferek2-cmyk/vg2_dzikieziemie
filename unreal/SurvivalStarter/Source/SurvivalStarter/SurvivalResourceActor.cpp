#include "SurvivalResourceActor.h"
#include "SurvivalVitalsComponent.h"
#include "Components/StaticMeshComponent.h"

/** Creates a visible primitive for interaction traces. */
ASurvivalResourceActor::ASurvivalResourceActor()
{
    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ResourceMesh"));
    SetRootComponent(Mesh);
    Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (Sphere.Succeeded()) Mesh->SetStaticMesh(Sphere.Object);
    SetActorScale3D(FVector(0.45f));
}

/** Applies bounded resource recovery to the recipient once. */
void ASurvivalResourceActor::Collect(USurvivalVitalsComponent* TargetVitals)
{
    if (bCollected || !IsValid(TargetVitals)) return;
    bCollected = true;
    TargetVitals->Consume(FMath::Max(0.f, FoodRestore), FMath::Max(0.f, WaterRestore));
    Destroy();
}
