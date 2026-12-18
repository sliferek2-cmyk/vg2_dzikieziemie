#include "SurvivalBuildActor.h"
#include "Net/UnrealNetwork.h"
#include "SurvivalArt.h"
#include "SurvivalStationModel.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

/** A cube with physical collision acts as a modular building piece. */
ASurvivalBuildActor::ASurvivalBuildActor()
{
    bReplicates=true;
    SetReplicateMovement(true);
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
    NetPiece=static_cast<int32>(Piece);
    const auto Def=SurvivalBuild::Definition(Piece);
    Mesh->SetRelativeScale3D(FVector(Def.Width,Def.Depth,Def.Height)/100.);
    RefreshStation();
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
        case Piece::Door:return TEXT("Door");
        case Piece::Roof:return TEXT("Roof");
        case Piece::Field:return TEXT("Field");
        case Piece::Storage:return TEXT("Storage");
        case Piece::Bed:return TEXT("Bed");
        case Piece::Well:return TEXT("Well");
        case Piece::Market:return TEXT("Market");
        case Piece::Workshop:return TEXT("Workshop");
        case Piece::Pen:return TEXT("Pen");
        case Piece::Hearth:return TEXT("Hearth");
        default:return TEXT("Unknown");
    }
}

/** Register authoritative world state. */
void ASurvivalBuildActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const {
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ASurvivalBuildActor,NetPiece);
}
/** Recreate the paid structure on clients. */
void ASurvivalBuildActor::OnRepPiece(){SetPiece(static_cast<SurvivalBuild::Piece>(NetPiece));MarkPaid();}

/** Match the selected recipe while keeping the collision hull stable. */
void ASurvivalBuildActor::RefreshStation(){
    for(auto& Component:Details) if(Component) Component->DestroyComponent();
    Details.Reset();
    const auto Def=SurvivalBuild::Definition(Piece);
    const auto Parts=DzStation::Parts(Piece);
    Mesh->SetVisibility(Parts.empty(),false);
    for(const auto& P:Parts){
        auto* Detail=NewObject<UStaticMeshComponent>(this);
        Detail->SetStaticMesh(Mesh->GetStaticMesh());
        Detail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Detail->SetupAttachment(Mesh);
        Detail->SetRelativeLocation(FVector(P.X*100/Def.Width,P.Y*100/Def.Depth,(P.Z-Def.Height*.5)*100/Def.Height));
        Detail->SetRelativeScale3D(FVector(P.W/Def.Width,P.D/Def.Depth,P.H/Def.Height));
        Detail->RegisterComponent();
        SurvivalArt::Apply(*Detail,P.Stone?TEXT("StoneWall"):TEXT("Timber"));
        Details.Add(Detail);
    }
}
