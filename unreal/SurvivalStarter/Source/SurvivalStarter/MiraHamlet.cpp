#include "MiraHamlet.h"
#include "MiraRoad.h"
#include "SurvivalCharacter.h"
#include "SurvivalSceneryActor.h"
#include "SurvivalArt.h"
#include "SurvivalAvatarView.h"
#include "SurvivalMentorModel.h"
#include "MiraWalkPose.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

namespace {
FVector HamletPoint(const FVector& Origin,MiraRoad::Point P){
    return Origin+FVector(P.X,P.Y,P.Z);
}
}
AMiraResident::AMiraResident(){
    PrimaryActorTick.bCanEverTick=false;
    Figure=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Resident"));
    SetRootComponent(Figure);
    Figure->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Figure->SetCanEverAffectNavigation(false);
    Figure->SetGenerateOverlapEvents(false);
}
void AMiraResident::Dress(int K,int Index){
    auto Style=SurvivalMentor::Appearance();
    Style.Set(SurvivalAvatar::Body,(K+Index)%2);
    Style.Set(SurvivalAvatar::Hair,K+Index);
    Style.Set(SurvivalAvatar::Dye,K+Index*2);
    Style.Set(SurvivalAvatar::Tunic,Index+K);
    Style.Set(SurvivalAvatar::Leather,Index*2+K);
    Style.Set(SurvivalAvatar::Beard,Index==1&&Style.Value[SurvivalAvatar::Body]?1:0);
    Style.Set(SurvivalAvatar::Build,3+Index*2);
    Clock=Index*1.7+K;
    const auto Bind=[this](SurvivalAvatar::Point P){
        Arms.Add(SurvivalMentor::ArmWeight(P));return SurvivalMentor::RestPose(P);
    };
    if(!SurvivalAvatar::Rebuild(*Figure,Style,Bind)){
        UE_LOG(LogTemp,Warning,TEXT("Mira resident avatar unavailable in biome %d"),K);
        return;
    }
    if(const auto* Section=Figure->GetProcMeshSection(0)){
        for(const auto& V:Section->ProcVertexBuffer){Rest.Add(V.Position);RestNormals.Add(V.Normal);}
        Positions.SetNumUninitialized(Rest.Num());Normals.SetNumUninitialized(Rest.Num());
    }
}
void AMiraResident::Follow(int K,int Step,int Ms,int Index,const FVector& Origin,const FVector& Viewer,float Dt){
    const auto Site=HamletPoint(Origin,MiraRoad::Walker(K,Step,Ms,Index));
    const double Run=MiraRoad::Distance(Ms,Index);
    const int Dir=MiraRoad::Direction(Step);
    const bool Walking=Dir&&Run>0&&Run<MiraRoad::Span;
    const double Range=FVector::Dist2D(Site,Viewer);
    const double Yaw=Walking?MiraRoad::Sites[K].Angle+(Dir<0?180.:0.):
        Range<380?(Viewer-Site).Rotation().Yaw:MiraRoad::Sites[K].Angle+90.+(Index-1)*32.;
    const double Facing=Dt<=0.?Yaw:SurvivalMentor::Turn(GetActorRotation().Yaw,Yaw,Dt);
    SetActorLocationAndRotation(Site,FRotator(0,Facing,0));
    Clock+=Dt;Delay-=Dt;
    Blend=FMath::Clamp(Blend+(Walking?1.:-1.)*Dt*6.,0.,1.);
    if(Delay>0||Range>5600||Rest.IsEmpty()||Rest.Num()!=Arms.Num())return;
    Delay=Range>2200?.1:1./24.;
    const double Hunched=Step==6&&Ms>0?.6:0.;
    const double Wave=Step==5&&Ms==MiraRoad::EndMs&&Range<380?.7:0.;
    SurvivalMentor::PoseWalker(Figure.Get(),Rest,RestNormals,Positions,Normals,Arms,Run,Clock,Blend,Hunched,Wave,.05*FMath::Sin(Clock));
}

AMiraHamlet::AMiraHamlet(){
    PrimaryActorTick.bCanEverTick=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Hamlet")));
    Hearth=CreateDefaultSubobject<UPointLightComponent>(TEXT("Lantern"));
    Hearth->SetupAttachment(GetRootComponent());
    Hearth->SetCastShadows(false);
    Hearth->SetAttenuationRadius(560.f);
    Hearth->SetLightColor(FLinearColor(1.f,.39f,.09f));
    Hearth->SetVisibility(false);
}
void AMiraHamlet::Piece(double X,double Y,double Z,double W,double D,double H,const TCHAR* Mat,double Roll,bool Solid,bool Change){
    if(!Cube)return;
    const auto Ground=HamletPoint(Base,MiraRoad::At(Biome,X,Y));
    auto* Part=NewObject<UStaticMeshComponent>(this);
    Part->SetStaticMesh(Cube);Part->SetupAttachment(GetRootComponent());
    Part->SetCanEverAffectNavigation(false);Part->SetGenerateOverlapEvents(false);
    Part->SetCollisionEnabled(Solid?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
    Part->SetRelativeScale3D(FVector(W,D,H)*.01);
    Part->SetRelativeLocationAndRotation(Ground-GetActorLocation()+FVector(0,0,Z),FRotator(0,MiraRoad::Sites[Biome].Angle,Roll));
    SurvivalArt::Apply(*Part,Mat);Part->RegisterComponent();
    if(Change)Details.Add(Part);
}
void AMiraHamlet::Open(int K,const FVector& Origin){
    Biome=K;Base=Origin;
    Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    for(int Side=-1;Side<=1;++Side){
        const double X=Side*MiraRoad::Span;
        Piece(X,302,70,410,228,280,Side==1?TEXT("StoneWall"):TEXT("Timber"),0,true);
        for(int Sign:{-1,1}){
            Piece(X,302+Sign*72,249,464,184,22,Side==1?TEXT("Timber"):TEXT("Leather"),Sign*30);
            Piece(X+Sign*185,172,78,21,24,285,TEXT("Timber"));
            Piece(X+Sign*130,171,129,67,13,72,TEXT("StoneWall"));
            Piece(X+Sign*130,158,129,9,14,78,TEXT("Timber"));
        }
        Piece(X,176,77,87,20,174,TEXT("Leather"));
        Piece(X+140,315,285,49,46,145,TEXT("StoneWall"));
        if(Side==1)for(int J=-3;J<=3;++J)Piece(X+J*58,147,94,12,16,215,TEXT("Timber"));
        if(Side==-1)Piece(X,145,192,132,27,19,TEXT("Brass"));
    }
    // Mark each household with its own timber rack and bundles from the local trade.
    for(int I=0;I<2+K%3;++I){
        const int Height=46+((K*7+I*3)%5)*13;
        Piece(285+I*43,295,Height*.5,38,78,Height,K%2?TEXT("Leather"):TEXT("Timber"));
        Piece(285+I*43,295,Height+3,13,82,8,TEXT("Brass"));
    }
    for(int J=0;J<MiraRoad::People;++J){
        FActorSpawnParameters Args;Args.Owner=this;Args.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* Person=GetWorld()->SpawnActor<AMiraResident>(HamletPoint(Base,MiraRoad::Walker(K,0,0,J)),FRotator(0,MiraRoad::Sites[K].Angle+90,0),Args);
        Residents.Add(Person);
        if(Person)Person->Dress(K,J);
    }
}
void AMiraHamlet::Decorate(int Phase){
    for(auto& Prop:Details)if(IsValid(Prop.Get()))Prop->DestroyComponent();
    Details.Reset();State=Phase;
    const bool Settled=Phase==5||Phase==6;
    const double X=Settled?MiraRoad::Direction(Phase)*MiraRoad::Span:0.;
    if(Phase!=0){
        for(int J=0;J<3;++J)Piece(0,145,46+J*48,139,14,22,TEXT("Timber"),0,false,true);
        Piece(-140,-255,23,105,66,34,TEXT("Timber"),57,false,true);
    }
    if(Phase==0||Settled){
        for(int J=-1;J<=1;++J){
            Piece(X+J*139,-294,16,110,174,38,TEXT("Timber"),0,false,true);
            Piece(X+J*139,-294,46,95,162,20,Phase==6?TEXT("Leather"):TEXT("Cloth"),0,false,true);
        }
    }
    if(Phase==5){
        for(int Sign:{-1,1})Piece(X+Sign*238,-264,80,10,11,205,TEXT("Timber"),0,false,true);
        Piece(X,-264,180,480,5,5,TEXT("Leather"),0,false,true);
        for(int J=-2;J<=2;++J)Piece(X+J*83,-263,144,61,6,75,TEXT("Cloth"),0,false,true);
    }
    if(Phase==6){
        for(int J=-5;J<=5;++J)Piece(X+J*54,-398,61,24,25,178,TEXT("Timber"),0,false,true);
        Piece(X,-399,120,604,24,22,TEXT("Timber"),0,false,true);
    }
    Hearth->SetVisibility(Phase==0||Settled);
    Hearth->SetIntensity(Phase==6?550.f:3300.f);
    Hearth->SetWorldLocation(HamletPoint(Base,MiraRoad::At(Biome,X,83))+FVector(0,0,148));
}
void AMiraHamlet::Refresh(int Step,int Ms,const FVector& Viewer,float Dt){
    const int Phase=Ms==0?0:Ms<MiraRoad::EndMs?1:Step;
    if(Phase!=State)Decorate(Phase);
    for(int I=0;I<Residents.Num();++I)if(IsValid(Residents[I].Get()))
        Residents[I]->Follow(Biome,Step,Ms,I,Base,Viewer,Dt);
}
void AMiraHamlet::EndPlay(const EEndPlayReason::Type Reason){
    for(auto& Person:Residents)if(IsValid(Person.Get()))Person->Destroy();
    Super::EndPlay(Reason);
}
void ASurvivalCharacter::ClearMiraHamlets(){
    for(auto& H:Hamlets){if(H.IsValid())H->Destroy();H.Reset();}
}
void ASurvivalCharacter::MiraMigration(float Dt){
    const FVector Origin=Valley->ValleyOrigin,Viewer=GetActorLocation();
    const double Elapsed=MigrationFraction+FMath::Clamp(double(Dt),0.,1.)*1000.;
    const int Delta=FMath::FloorToInt(Elapsed);MigrationFraction=Elapsed-Delta;
    for(int K=0;K<10;++K){
        auto& H=Hamlets[K];
        const FVector Site=HamletPoint(Origin,MiraRoad::At(K,0,0));
        const double Range=FVector::Dist2D(Viewer,Site);
        auto& Ms=Mira.RoadMs[K];
        const int Step=Mira.After[K].Step;
        Ms=MiraRoad::Advance(Step,Ms,Delta,Range<3800.);
        if(Range>11500.&&H.IsValid()){H->Destroy();H.Reset();}
        if(!H.IsValid()&&Range<9600.){
            FActorSpawnParameters Args;Args.Owner=this;Args.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            H=GetWorld()->SpawnActor<AMiraHamlet>(Site,FRotator::ZeroRotator,Args);
            if(H.IsValid())H->Open(K,Origin);
        }
        if(H.IsValid())H->Refresh(Step,Ms,Viewer,Dt);
    }
}
