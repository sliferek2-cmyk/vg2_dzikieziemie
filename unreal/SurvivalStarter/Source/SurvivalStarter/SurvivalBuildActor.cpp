#include "SurvivalBuildActor.h"
#include "HousePlan.h"
#include "Engine/World.h"
#include "Components/PointLightComponent.h"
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
void ASurvivalBuildActor::SetPiece(SurvivalBuild::Piece InPiece,int32 Finish)
{
    Piece=InPiece;
    Variant=FMath::Clamp(Finish,0,6);
    NetPiece=SurvivalBuild::Code(Piece,Variant);
    const auto Def=SurvivalBuild::Definition(Piece);
    Mesh->SetRelativeScale3D(FVector(Def.Width,Def.Depth,Def.Height)/100.);
    RefreshStation();
    SetCandle(Piece==SurvivalBuild::Piece::Candelabra && GetNetMode()==NM_Standalone);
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
        case Piece::Window:return TEXT("Ściana z oknem");
        case Piece::LowWall:return TEXT("Półścianka");
        case Piece::Portal:return TEXT("Przejście");
        case Piece::Grille:return TEXT("Krata");
        case Piece::Column:return TEXT("Filar");
        case Piece::Paving:return TEXT("Posadzka");
        case Piece::StoneWindow:return TEXT("Okno w murze");
        case Piece::LowStone:return TEXT("Niski mur");
        case Piece::StoneArch:return TEXT("Brama");
        case Piece::StoneDoor:return TEXT("Drzwi w murze");
        case Piece::Battlement:return TEXT("Blanki");
        case Piece::Palisade:return TEXT("Palisada");
        case Piece::Table:return TEXT("Stół");
        case Piece::Bench:return TEXT("Ława");
        case Piece::Chair:return TEXT("Krzesło");
        case Piece::Shelf:return TEXT("Regał");
        case Piece::Rack:return TEXT("Stojak");
        case Piece::Trough:return TEXT("Koryto");
        case Piece::Woodpile:return TEXT("Stos drewna");
        case Piece::Planter:return TEXT("Donica");
        case Piece::Drying:return TEXT("Suszarnia");
        case Piece::Cart:return TEXT("Wózek");
        case Piece::Candelabra:return TEXT("Świecznik");
        case Piece::Rug:return TEXT("Dywan");
        case Piece::Banner:return TEXT("Chorągiew");
        case Piece::Urn:return TEXT("Amfora");
        case Piece::Mosaic:return TEXT("Mozaika");
        case Piece::Obelisk:return TEXT("Obelisk");
        case Piece::Basin:return TEXT("Misa");
        case Piece::Throne:return TEXT("Tron");
        case Piece::Totem:return TEXT("Totem");
        default:return TEXT("Unknown");
    }
}

/** Register authoritative world state. */
void ASurvivalBuildActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const {
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ASurvivalBuildActor,NetPiece);
    DOREPLIFETIME(ASurvivalBuildActor,Wear);
}
/** Recreate the paid structure on clients. */
void ASurvivalBuildActor::OnRepPiece(){if(!SurvivalBuild::ValidCode(NetPiece)) return;SetPiece(static_cast<SurvivalBuild::Piece>(NetPiece%SurvivalBuild::Stride),NetPiece/SurvivalBuild::Stride);MarkPaid();}

/** Match the selected recipe while keeping the collision hull stable. */
void ASurvivalBuildActor::RefreshStation(){
    for(auto& Component:Details) if(Component) Component->DestroyComponent();
    Details.Reset();
    for(auto& O:Ornaments) if(O) O->DestroyComponent();Ornaments.Reset();
    const auto Def=SurvivalBuild::Definition(Piece);
    const auto Parts=DzStation::Parts(Piece);
    Mesh->SetVisibility(Parts.empty(),false);
    const bool Door=SurvivalBuild::Doorway(Piece);
    const bool Open=Door || Piece==SurvivalBuild::Piece::Window || Piece==SurvivalBuild::Piece::StoneWindow ||
        Piece==SurvivalBuild::Piece::Portal || Piece==SurvivalBuild::Piece::StoneArch || Piece==SurvivalBuild::Piece::Grille;
    Mesh->SetCollisionEnabled(Open?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryAndPhysics);
    for(const auto& P:Parts){
        auto* Detail=NewObject<UStaticMeshComponent>(this);
        Detail->SetStaticMesh(Mesh->GetStaticMesh());
        if(Open) Detail->SetCollisionProfileName(TEXT("BlockAll"));
        else Detail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Detail->SetupAttachment(Mesh);
        Detail->SetRelativeLocation(FVector(P.X*100/Def.Width,P.Y*100/Def.Depth,(P.Z-Def.Height*.5)*100/Def.Height));
        Detail->SetRelativeScale3D(FVector(P.W/Def.Width,P.D/Def.Depth,P.H/Def.Height));
        Detail->RegisterComponent();
        // Each component starts with the engine cube's Color material.
        const int32 Index=Details.Num();
        const int32 Style=Variant==6 || Variant==0?0:Variant;
        auto Tint=[&](FLinearColor Shade){
            if(auto* Mat=Detail->CreateDynamicMaterialInstance(0)) Mat->SetVectorParameterValue(TEXT("Color"),Shade);
        };
        using B=SurvivalBuild::Piece;
        const bool Trim=P.W<=18 || P.H<18;
        const TCHAR* Grain=Piece==B::Floor || Piece==B::Paving?TEXT("OakFloor"):
            Piece==B::Roof?TEXT("Oak"):
            Door && Index==3?TEXT("OakDoor"):
            SurvivalBuild::OnEdge(Piece) || Piece==B::Column?(Trim?TEXT("OakFrame"):TEXT("Oak")):
            TEXT("OakFurniture");
        if(Style==1) Tint(FLinearColor(.33f,.068f,.026f));
        else if(Style==2) SurvivalArt::Apply(*Detail,Grain);
        else if(Style==3) SurvivalArt::Apply(*Detail,TEXT("StoneWall"));
        else if(Style==4) Tint(FLinearColor(.65f,.178f,.046f));
        else if(Style==5) SurvivalArt::Apply(*Detail,TEXT("Steel"));
        else if(P.Finish==1) SurvivalArt::Apply(*Detail,TEXT("Brass"));
        else if(P.Finish==2) Tint(FLinearColor(.54f,.17f,.08f));
        else if(P.Finish==3) SurvivalArt::Apply(*Detail,TEXT("Berry"));
        else if(P.Finish==4) Tint(FLinearColor(.94f,.8f,.52f));
        else if(P.Finish==5) SurvivalArt::Apply(*Detail,TEXT("Forged"));
        else SurvivalArt::Apply(*Detail,P.Stone?TEXT("StoneWall"):Grain);
        if(Variant==6){
            // Trim follows each board, including moving door leaves, without changing collision.
            auto Band=[&](FVector Pos,FVector Scale){
                auto* Trim=NewObject<UStaticMeshComponent>(this);
                Trim->SetStaticMesh(Mesh->GetStaticMesh());Trim->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Trim->SetupAttachment(Detail);Trim->SetRelativeLocation(Pos);Trim->SetRelativeScale3D(Scale);
                Trim->RegisterComponent();SurvivalArt::Apply(*Trim,TEXT("Brass"));Ornaments.Add(Trim);
            };
            if(P.H>16.) Band(FVector(0,0,39),FVector(1.035,1.055,FMath::Clamp(4./P.H,.023,.14)));
            else Band(FVector(0,-43,0),FVector(1.012,.075,1.07));
        }
        Details.Add(Detail);
    }
}

/** Use one movable, shadow-free light per lit candelabrum. */
void ASurvivalBuildActor::SetCandle(bool Lit)
{
    bLit=Lit && Piece==SurvivalBuild::Piece::Candelabra;
    if(bLit && !CandleLight){
        CandleLight=NewObject<UPointLightComponent>(this);
        CandleLight->SetupAttachment(Mesh);
        CandleLight->SetAbsolute(false,false,true);
        CandleLight->SetRelativeLocation(FVector(0,0,49));
        CandleLight->SetMobility(EComponentMobility::Movable);
        CandleLight->SetCastShadows(false);
        CandleLight->SetLightColor(FLinearColor(1.f,.43f,.12f));
        CandleLight->SetAttenuationRadius(385.f);
        CandleLight->SetIntensity(1250.f);
        CandleLight->RegisterComponent();
    }
    if(CandleLight) CandleLight->SetVisibility(bLit);
    if(Piece==SurvivalBuild::Piece::Candelabra){
        for(int I:{5,8,11}) if(Details.IsValidIndex(I)) Details[I]->SetVisibility(bLit,true);
    }
}

/** A full bay frame stays solid while the leaf opens. Do not close on a pawn. */
void ASurvivalBuildActor::ToggleDoor()
{
    if(!SurvivalBuild::Doorway(Piece) || Details.Num()!=4) return;
    auto* Leaf=Details[3].Get();
    const bool Closing=!Leaf->IsVisible();
    if(Closing && GetWorld()->OverlapBlockingTestByChannel(Leaf->GetComponentLocation(),GetActorQuat(),ECC_Pawn,FCollisionShape::MakeBox(FVector(51,5,100)),FCollisionQueryParams(SCENE_QUERY_STAT(CloseDoor),false,this))) return;
    Leaf->SetVisibility(Closing,true);
    Leaf->SetCollisionEnabled(Closing?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
}

/** Scenario-specific carpentry belongs to each module and leaves with it on dismantling. */
void ASurvivalBuildActor::DressHouse(int32 Shape){
    using namespace House50;
    if(!Shape || HouseShape || !Allowed(Piece,Shape)) return;
    HouseShape=Shape;
    if(Half(Shape)){
        FVector Scale=Mesh->GetRelativeScale3D();Scale.X*=.5;Mesh->SetRelativeScale3D(Scale);
    }
    const auto Box=[&](double X,double Y,double Z,double W,double D,double H,const TCHAR* Surface,double Slope=0.,USceneComponent* Parent=nullptr){
        auto* Beam=NewObject<UStaticMeshComponent>(this);
        Beam->SetupAttachment(Parent?Parent:Mesh.Get());Beam->SetStaticMesh(Mesh->GetStaticMesh());
        Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision);Beam->SetCanEverAffectNavigation(false);
        Beam->SetAbsolute(false,false,true);
        const auto WorldPoint=GetActorLocation()+GetActorQuat().RotateVector(FVector(X,Y,Z));
        Beam->SetWorldLocationAndRotation(WorldPoint,GetActorQuat()*FRotator(Slope,0,0).Quaternion());
        Beam->SetWorldScale3D(FVector(W,D,H)/100.);
        SurvivalArt::Apply(*Beam,Surface);Beam->RegisterComponent();
        Ornaments.Add(Beam);
    };
    const TCHAR *Dark=TEXT("OakFrame"),*Wood=TEXT("Oak"),*Rock=TEXT("StoneWall"),*Red=TEXT("Berry"),*Metal=TEXT("Brass");
    if(Shape>=RoofWest && Shape<=RidgeStart){
        const int End=Shape>=WestStart?-1:Shape>=WestEnd?1:0;
        const int Dir=Half(Shape)?0:(Shape==RoofWest || Shape==WestStart || Shape==WestEnd?-1:1);
        if(Dir){
            const double Pitch=-Dir*29.;
            // 2.9 m run, with a 40 cm overhang and a timber fascia.
            Box(-5*Dir,End*15,96,332,200+30*std::abs(End),12,TEXT("OakRoof"),Pitch);
            for(int j=0;j<10;j++){
                double Local=14.5+29*j;
                Box((Local-150)*Dir,End*15,176-Local*.554,34,200+30*std::abs(End),6,TEXT("OakRoof"),Pitch);
            }
            Box(139*Dir,End*15,8,13,200+30*std::abs(End),22,Dark);
            Box(99*Dir,0,2,16,200,21,Dark);
            if(End){
                Box(-5*Dir,End*130,99,336,13,26,Wood,Pitch);
                for(int j=0;j<11;j++){
                    double Dist=60+j*18.;double H=162-Dist*.554;
                    Box((Dist-150)*Dir,End*98,5+H/2,18.3,12,H,Wood);
                }
                Box(0,End*108,7,202,18,18,Dark);
                Box(-2*Dir,End*108,56,186,12,10,Dark,Pitch);
            }
        }else{
            Box(0,End*15,175,25,200+30*std::abs(End),20,Dark);
            if(End){
                Box(0,End*98,70,102,12,140,Wood);
                Box(0,End*109,80,16,17,171,Dark);
                Box(0,End*108,7,103,18,18,Dark);
            }
        }
        // Exposed ceiling joists at the junctions.
        Box(0,96,-12,Half(Shape)?100:200,10,10,Dark);
    }else if(Shape==Linen){
        Box(0,0,7,84,171,13,TEXT("Cloth"));
        Box(0,56,17,62,38,10,TEXT("Cloth"));
        Box(0,-29,15,88,109,9,Red);
        for(int i:{-1,1}) Box(i*36,79,11,10,10,63,Dark);
        Box(0,81,27,84,8,29,Dark);
        Box(0,-64,20,89,6,2,Metal);
    }else if(Shape==Furnished){
        if(Piece==SurvivalBuild::Piece::Table){
            Box(0,0,39,34,82,2,Red);
            for(int i:{-1,1}){
                Box(40*i,3,40,28,26,3,TEXT("Cloth"));
                Box(33*i,-24,44,10,10,11,Metal);
            }
            Box(0,0,50,16,16,19,TEXT("Leather"));
            Box(0,0,62,9,9,7,Metal);
        }else{
            const TCHAR* Paint[]={Red,TEXT("Leaves"),Dark,TEXT("Cloth"),TEXT("Leather")};
            for(int I=0;I<3;++I)for(int J=0;J<8;++J){
                double Height=20.+(I*7+J*3)%14;
                Box(-50+J*13,0,-69+51*I+Height*.5,11,23,Height,Paint[(I+J)%5]);
            }
        }
    }else if(Shape==Threshold || (Shape>=Front && Shape<=ShortSide)){
        const double W=Half(Shape)?100:200;
        for(int I:{-1,1}){
            Box(I*(W/2-6),0,0,12,29,220,Dark);
            Box(0,I*12,98,W,7,17,Dark);
            Box(0,I*12,-108,W,8,19,Rock);
        }
        if(Piece==SurvivalBuild::Piece::Window){
            for(int I:{-1,1}){
                Box(0,0,I>0?65:-22,133,33,8,Dark);
                Box(59*I,0,21,7,25,90,Dark);
            }
            if(Shape==Front){
                for(int I:{-1,1}){
                    Box(80*I,15,21,28,5,89,TEXT("OakDoor"));
                    for(int J:{-1,1}) Box(80*I,19,21+J*31,30,4,5,Dark);
                }
                Box(0,22,-34,125,21,15,Dark);
                for(int J=-6;J<=6;++J){
                    Box(J*9,22,-23+(J*J)%5,13,16,10+J%3,TEXT("Leaves"));
                    if(J%2) Box(9*J,22,-13+(J*J)%5,6,6,7,Red);
                }
            }
            Box(0,0,26,110,15,5,Dark);
            Box(0,0,19,5,16,79,Dark);
            for(int I:{-1,1}) Box(0,I*11,-56,W,6,6,Dark);
        }
        if(Shape==Threshold && Details.Num()==4){
            for(int I:{-1,1}){
                Box(I*54,0,-9,6,26,202,Dark);
                for(int J:{-1,1}) Box(0,I*5,-9+J*65,100,3,10,Dark,0,Details[3].Get());
                Box(-34,I*8,-10,8,9,11,Metal,0,Details[3].Get());
            }
            Box(0,0,96,119,27,12,Dark);
        }
    }
}
