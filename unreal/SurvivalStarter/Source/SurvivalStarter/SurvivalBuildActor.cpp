#include "SurvivalBuildActor.h"
#include "SurvivalArt.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

/** A cube with physical collision acts as a modular building piece. */
ASurvivalBuildActor::ASurvivalBuildActor()
{
    Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Construction"));
    SetRootComponent(Mesh);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(Cube.Succeeded()) Mesh->SetStaticMesh(Cube.Object);
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
}

/** Applies exact recipe dimensions and a wood/stone material tint. */
void ASurvivalBuildActor::SetPiece(SurvivalBuild::Piece InPiece)
{
    Piece=InPiece;
    const auto Def=SurvivalBuild::Definition(Piece);
    Mesh->SetRelativeScale3D(FVector(Def.Width,Def.Depth,Def.Height)/100.);
    if(SurvivalArt::Apply(*Mesh,Piece==SurvivalBuild::Piece::StoneWall?TEXT("StoneWall"):TEXT("Timber"))) return;
    if(auto* Mat=Mesh->CreateDynamicMaterialInstance(0))
        Mat->SetVectorParameterValue(TEXT("Color"),Piece==SurvivalBuild::Piece::StoneWall?FLinearColor(.35f,.38f,.4f):FLinearColor(.33f,.16f,.065f));
}

/** Returns the display name for the build selector. */
FString ASurvivalBuildActor::PieceName(SurvivalBuild::Piece Type)
{
    using SurvivalBuild::Piece;
    switch(Type) {
        case Piece::Floor:return TEXT("Wood floor");
        case Piece::Wall:return TEXT("Wood wall");
        case Piece::Fence:return TEXT("Fence");
        case Piece::StoneWall:return TEXT("Stone wall");
        default:return TEXT("Unknown");
    }
}
