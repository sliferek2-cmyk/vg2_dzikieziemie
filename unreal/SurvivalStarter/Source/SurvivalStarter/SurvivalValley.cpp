#include "SurvivalBiomes.h"
#include "SurvivalSceneryActor.h"
#include "SurvivalValleyModel.h"
#include "SurvivalArt.h"
#include "Scalability.h"
#include "SurvivalTreeWind.h"
#include "SurvivalHarvestActor.h"
#include "SurvivalResourceActor.h"
#include "ProceduralMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

/** Scatter a compact tuft group with independent roots following the terrain triangles. */
static void AddMeadowPatch(TArray<FTransform>& Plants,FRandomStream& Random,
    const FVector& Origin,const FQuat& Basis,double X,double Y)
{
    using namespace DzValley;
    if(!MeadowAllowed(X,Y)) return;
    const double Density=Meadow(X,Y);
    if(Random.FRand()>.42+.58*Density) return;
    const int Count=1+int(3.9*Density);
    for(int L=0;L<Count;++L){
        const double PX=X+(L?Random.FRandRange(-99.f,99.f):0.f);
        const double PY=Y+(L?Random.FRandRange(-99.f,99.f):0.f);
        if(L && !MeadowAllowed(PX,PY)) continue;
        const double Scale=(.75+.7*Density)*Random.FRandRange(.74f,1.22f);
        const auto Base=Origin+FVector(PX,PY,SurfaceZ(PX,PY)-2.);
        Plants.Emplace(FRotator(0,Random.FRand()*360.,0).Quaternion()*Basis,Base,FVector(Scale));
    }
}

/** Local extension of the starter level. Build synchronous collision before any gathering sites. */
void ASurvivalSceneryActor::ExtendValley()
{
    using namespace DzValley;
    auto* World=GetWorld();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ValleyBase),false,this);
    if(auto* PC=World->GetFirstPlayerController()) Query.AddIgnoredActor(PC->GetPawn());
    FHitResult Floor;
    const auto Start=GetActorLocation();
    if(!World->LineTraceSingleByChannel(Floor,Start,Start-FVector(0,0,500),ECC_Visibility,Query)) return;
    ValleyOrigin=FVector(Start.X,Start.Y,Floor.ImpactPoint.Z);
    auto* Land=NewObject<UProceduralMeshComponent>(this,TEXT("DZValleyTerrain"));
    if(GetNetMode()!=NM_Standalone)Land->SetNetAddressable();
    Land->SetupAttachment(Root);
    Land->SetCollisionProfileName(TEXT("BlockAll"));
    Land->bUseComplexAsSimpleCollision=true;
    Land->SetCanEverAffectNavigation(false);
    Land->RegisterComponent();
    Land->SetWorldLocation(ValleyOrigin);
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<int32> Faces;
    constexpr int Row=Segments+1;
    for(int I=0;I<Row;++I) for(int J=0;J<Row;++J){
        const double X=I*Step-Half,Y=J*Step-Half;
        const int K=P.Add(FVector(X,Y,Height(X,Y)));
        N.Add(FVector(Height(X-100,Y)-Height(X+100,Y),Height(X,Y-100)-Height(X,Y+100),200.).GetSafeNormal());
        UV.Add(FVector2D(X/200.,Y/200.));
        if(I && J) Faces.Append({K-Row-1,K-Row,K,K-Row-1,K,K-1});
    }
    Land->CreateMeshSection(0,P,Faces,N,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),true);
    SurvivalArt::Apply(*Land,TEXT("Ground"));
    if(auto* Base=Cast<UStaticMeshComponent>(Floor.GetComponent())){
        Base->SetVisibility(false);
        Base->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    for(int Axis:{0,1}) for(int Sign:{-1,1}){
        auto* Wall=NewObject<UBoxComponent>(this);
        Wall->SetupAttachment(Root);
        Wall->SetBoxExtent(Axis?FVector(Half,50,5000):FVector(50,Half,5000));
        Wall->SetCollisionProfileName(TEXT("BlockAll"));
        Wall->SetHiddenInGame(true);
        Wall->RegisterComponent();
        Wall->SetWorldLocation(ValleyOrigin+(Axis?FVector(0,Sign*(Half+50),0):FVector(Sign*(Half+50),0,0)));
    }
    const auto At=[&](double X,double Y){return ValleyOrigin+FVector(X,Y,Height(X,Y));};
    int Nodes=0,Stacks=0;
    const auto Cache=[&](FVector Site){
        const ESurvivalItem Types[]={ESurvivalItem::Wood,ESurvivalItem::Stone,ESurvivalItem::Food};
        for(int I=0;I<3;++I){
            const auto Place=Site+FVector(0,(I-1)*65,20);
            if(!HasAuthority())continue;
            auto* Drop=World->SpawnActor<ASurvivalResourceActor>(Place,FRotator::ZeroRotator);
            if(!Drop) continue;
            Drop->ItemType=Types[I];Drop->Quantity=I==0?6:2;Drop->RefreshAppearance();
            ++Stacks;
        }
    };
    /** Assign resource identity before BeginPlay so art, tools and loot match. */
    const auto SpawnSite=[&](const FVector& Site,int Type,double Yaw){
        const FTransform T(FRotator(0,Yaw,0),Site);
        if(!HasAuthority())return;
        auto* Node=World->SpawnActorDeferred<ASurvivalHarvestActor>(ASurvivalHarvestActor::StaticClass(),T,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if(!Node) return;
        Node->bRock=Type>0;Node->Mineral=Type>1?Type-1:0;
        Node->FinishSpawning(T);
        ++Nodes;
    };
    for(int I=0;I<10;++I) for(int J=0;J<10;++J){
        const double X=Hub(I),Y=Hub(J);
        Cache(At(X,Y));
        for(int K=0;K<6;++K){
            const double A=(K+.5)*PI/3.;
            const auto Site=At(X+1020.*FMath::Cos(A),Y+1020.*FMath::Sin(A))+FVector(0,0,2);
            const int Type=K<4?Kind(I,J):K==4?0:1;
            SpawnSite(Site,Type,FMath::RadiansToDegrees(A));
        }
        for(int K=0;K<4;++K){
            const auto Extra=Satellite(I,J,K);
            const FVector Site=ValleyOrigin+FVector(Extra.X,Extra.Y,SurfaceZ(Extra.X,Extra.Y)+2.);
            SpawnSite(Site,Extra.Type,90.*K+13.*I+7.*J);
        }
    }
    Cache(At(800,0));
    const bool Vista=GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("DZVista"));
    // Startup console settings arrive after BeginPlay. Set the scatter budget before building HISM trees.
    const int32 Foliage=Vista?1:Scalability::GetQualityLevels().FoliageQuality;
    // Each group shares one mesh. Cull distant clusters rather than ticking decorative actors.
    const auto Scatter=[&](const TCHAR* Name,const TCHAR* Mat,int Samples,int Cull,int Band){
        auto* Group=NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
        Group->SetupAttachment(Root);
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetCanEverAffectNavigation(false);
        if(!SurvivalArt::ApplyGlade(*Group,Name,Mat)) return;
        Group->RegisterComponent();
        Group->SetCullDistances(Cull*4/5,Cull);
        const auto Basis=SurvivalArt::GladeRotation();
        TArray<FTransform> Plants;
        FRandomStream Random(8673+Band);
        for(int K=0;K<Samples;++K){
            const double X=Random.FRandRange(-49800.f,49800.f),Y=Random.FRandRange(-49800.f,49800.f);
            const int GroveKind=DzHabitat::At(X,Y);
            if(GroveKind>=0 && (Band==0 || Band==1 || Band==3 || GroveKind==2))continue;
            if(Band==2){
                AddMeadowPatch(Plants,Random,ValleyOrigin,Basis,X,Y);
                continue;
            }
            if(X*X+Y*Y<3100.*3100. || FMath::Min(FMath::Abs(X),FMath::Abs(Y))<520.) continue;
            const double D=std::hypot(X-Hub(Index(X)),Y-Hub(Index(Y)));
            if(D<1550.) continue;
            const double Wood=.5+.24*FMath::Sin(X/1680.)+.24*FMath::Cos(Y/2100.);
            if(Band==0 && Random.FRand()>Wood) continue;
            if(Band==3 && Random.FRand()>Wood*.74) continue;
            if(NearSatellite(X,Y,310.)) continue;
            const double Size=Random.FRandRange(.82f,1.56f);
            const double Lift=Band==1?28.*Size:Band==0?-12.:-3.;
            Plants.Emplace(FRotator(0,Random.FRand()*360.,0).Quaternion()*Basis,ValleyOrigin+FVector(X,Y,SurfaceZ(X,Y)+Lift),FVector(Size));
        }
        Group->AddInstances(Plants,false,true,false);
        if(Band==2 || Band==3){
            Group->SetCastShadow(false);
            UE_LOG(LogTemp,Display,TEXT("ValleyPlants mesh=%s count=%d quality=%d"),Name,Group->GetInstanceCount(),Foliage);
        }
    };
    Scatter(TEXT("GladePine"),TEXT("Leaves"),Vista?19600:12200,Vista?28500:12500,0);
    Scatter(TEXT("GladeRock"),TEXT("Stone"),2100,8400,1);
    Scatter(TEXT("GladeTuft"),TEXT("Grass"),MeadowSamples(Foliage),DzTreeWind::GrassCull(Foliage),2);
    Scatter(TEXT("GladeFern"),TEXT("Leaves"),MeadowSamples(Foliage)/6,4100,3);
    GrowBiomes();
    if(Vista){
        extern void DZBuildVista(ASurvivalSceneryActor&);
        DZBuildVista(*this);
    }
    UE_LOG(LogTemp,Display,TEXT("Valley1km size=%d nodes=%d stacks=%d origin=%s"),Segments*Step,Nodes,Stacks,*ValleyOrigin.ToString());
}
