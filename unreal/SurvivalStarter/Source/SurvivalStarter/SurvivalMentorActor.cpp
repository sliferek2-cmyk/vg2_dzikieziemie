#include "SurvivalMentorActor.h"
#include "SurvivalCharacter.h"
#include "SurvivalClimateDirector.h"
#include "SurvivalBuildActor.h"
#include "SurvivalHarvestActor.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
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
    const auto Bind=[this](SurvivalAvatar::Point P){
        Arms.Add(SurvivalMentor::ArmWeight(P));
        return SurvivalMentor::RestPose(P);
    };
    if(!SurvivalAvatar::Rebuild(*Avatar,SurvivalMentor::Appearance(),Bind)){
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

void ASurvivalMentorActor::StartTour(const FVector& Origin,const FVector& Forward,const FVector& Right,bool House)
{
    if(GetNetMode()!=NM_Standalone || !Avatar->GetNumSections()) return;
    const auto Side=FVector::DotProduct(GetActorLocation()-Origin,Right)<0.?-Right:Right;
    Trail[0]=GetActorLocation();
    Trail[1]=Origin+Forward*295.+Side*52.;
    Trail[2]=Origin+Forward*350.-Side*32.;
    Trail[3]=Origin+Forward*(House?445.:588.)+Side*38.;
    Trail[4]=Origin+Forward*(House?558.:815.)-Side*34.;
    TreeYaw=(-Side).Rotation().Yaw;
    for(TActorIterator<ASurvivalClimateDirector> It(GetWorld());It;++It){ Climate=*It;break; }
    const auto* Section=Avatar->GetProcMeshSection(0);
    for(const auto& V:Section->ProcVertexBuffer){
        Rest.Add(V.Position);
        RestNormals.Add(V.Normal);
    }
    Positions.SetNumUninitialized(Rest.Num());
    Normals.SetNumUninitialized(Rest.Num());
    bRoams=true;
}

/** Query both feet and torso. Ignore our own talk target, never stand on built pieces. */
bool ASurvivalMentorActor::TryStep(FVector Site,const APawn* Player)
{
    FCollisionQueryParams Query(SCENE_QUERY_STAT(GuideFloor),false,this);
    Query.AddIgnoredActor(Player);
    const FVector Here=GetActorLocation();
    FHitResult Floor;
    if(!GetWorld()->LineTraceSingleByChannel(Floor,Site+FVector(0,0,22),Site-FVector(0,0,28),ECC_Visibility,Query)
       || Floor.ImpactNormal.Z<.85 || Cast<ASurvivalBuildActor>(Floor.GetActor())
       || Cast<ASurvivalHarvestActor>(Floor.GetActor())) return false;
    Site.Z=Floor.ImpactPoint.Z+1.;
    if(FMath::Abs(Site.Z-Here.Z)>10.) return false;
    const auto Lift=FVector(0,0,94);
    if(GetWorld()->SweepTestByChannel(Here+Lift,Site+Lift,FQuat::Identity,ECC_Visibility,
          FCollisionShape::MakeCapsule(31.f,90.f),Query)) return false;
    if(FVector::DistSquared2D(Site,Player->GetActorLocation())<85.*85. &&
       FVector::DistSquared2D(Site,Player->GetActorLocation())<FVector::DistSquared2D(Here,Player->GetActorLocation())) return false;
    SetActorLocation(Site);
    Tour.Distance+=FVector::Dist2D(Here,Site);
    return true;
}

void ASurvivalMentorActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const auto* Player=UGameplayStatics::GetPlayerPawn(this,0);
    if(!Player) return;
    const auto Offset=Player->GetActorLocation()-GetActorLocation();
    const double Range=Offset.Size2D();
    const double Current=Avatar->GetComponentRotation().Yaw;
    if(!bRoams){
        if(Range>=25. && Range<500.)
            Avatar->SetWorldRotation(FRotator(0,SurvivalMentor::Turn(Current,Offset.Rotation().Yaw,DeltaSeconds),0));
        return;
    }
    if(const auto* Hero=Cast<ASurvivalCharacter>(Player);Hero && Hero->IsCreatingPlayer()) return;
    const double Dt=FMath::Clamp(double(DeltaSeconds),0.,.1);
    ClimateDelay-=Dt;
    if(ClimateDelay<=0.){
        ClimateDelay=.5;
        if(!Climate.IsValid())
            for(TActorIterator<ASurvivalClimateDirector> It(GetWorld());It;++It){ Climate=*It;break; }
        if(Climate.IsValid()){
            const auto View=Climate->GetClimate();
            bShort=View.bNight || View.Weather==TEXT("rain") || View.Weather==TEXT("snow");
        }
    }
    const double Facing=FVector::DotProduct(Player->GetControlRotation().Vector().GetSafeNormal2D(),-Offset.GetSafeNormal2D());
    const auto Prior=Tour.Action;
    Tour.Update(Dt,Range,Facing>.78,bShort);
    using SurvivalMentor::Task;
    const bool Travel=Tour.Action==Task::Travel;
    const auto Delta=Travel?Trail[Tour.Next()]-GetActorLocation():FVector::ZeroVector;
    double Target=Offset.Rotation().Yaw;
    if(Travel) Target=Delta.Rotation().Yaw;
    else if(Tour.Action==Task::Inspect) Target=TreeYaw;
    else if(Tour.Action==Task::Watch) Target=TreeYaw+180.+42.*FMath::Sin(Tour.Clock*1.35);
    const double Yaw=SurvivalMentor::Turn(Current,Target,Dt);
    Avatar->SetWorldRotation(FRotator(0,Yaw,0));
    bool Moving=false;
    if(Travel && FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw,Target))<14.){
        const double Left=Delta.Size2D();
        const double Advance=FMath::Min(Left,(bShort?135.:108.)*Dt);
        if(Left<.1) Tour.Arrive(Tour.Next());
        else if(TryStep(GetActorLocation()+Delta.GetSafeNormal2D()*Advance,Player)){
            Moving=true;
            if(Advance>=Left) Tour.Arrive(Tour.Next());
        } else Tour.Reverse();
    }
    if(Prior!=Tour.Action && FParse::Param(FCommandLine::Get(),TEXT("DZCheck"))){
        UE_LOG(LogTemp,Display,TEXT("GuideTour action=%d stop=%d walked=%.1f short=%d"),
            int(Tour.Action),Tour.Stop,Tour.Distance,bShort);
    }
    Animate(Dt,Moving,Range);
}

/** Pose the cached fitted mesh. Phase follows distance so a pause cannot advance a step. */
void ASurvivalMentorActor::Animate(double Dt,bool Moving,double Range)
{
    using SurvivalMentor::Task;
    const auto Blend=[Dt](double& Value,bool Active,double Rate){
        Value=FMath::Clamp(Value+(Active?1.:-1.)*Dt*Rate,0.,1.);
    };
    Blend(Walk,Moving,5.);
    Blend(Lean,Tour.Action==Task::Inspect && Tour.Pause<2.8 && Tour.Pause>.6,1.8);
    Blend(Hello,(Tour.Action==Task::Welcome && Range<600. && Tour.Pause>0.6) ||
          (Tour.Action==Task::Talk && Tour.Attention>2.3 && Tour.Reply==0.),2.6);
    PoseDelay-=Dt;
    if(PoseDelay>1.e-5 || Range>3600.) return;
    PoseDelay=Range>1400.?1./12.:1./30.;
    const double Phase=Tour.Clock;
    const double Nod=Tour.Reply>.1?.15*FMath::Sin(Tour.Reply*4.7):0.;
    const double Bob=SurvivalMentor::HipDrop(Tour.Distance,Walk);
    const FQuat Spine(FVector::RightVector,.56*Lean+.012*FMath::Sin(Phase*2.7));
    const FQuat HeadTurn(FVector::RightVector,Nod+.21*Lean);
    struct Limb {FQuat Thigh,Shin,Arm,Forearm;};
    Limb Sides[2];
    for(int I=0;I<2;++I){
        const auto Step=SurvivalMentor::Step(Tour.Distance+I*53.);
        const double Swing=Step.Forward*Walk;
        const auto Leg=SurvivalMentor::SolveLeg(Step,Walk,Bob);
        const double Wave=I?Hello:0.;
        Sides[I]={FQuat(FVector::RightVector,Leg.Thigh),
                  FQuat(FVector::RightVector,Leg.Shin),
                  FQuat(FVector::RightVector,Swing/117.-Wave*.85-Lean*.26),
                  FQuat(FVector::ForwardVector,Wave*(.18+.28*FMath::Sin(Phase*8.)))*
                  FQuat(FVector::RightVector,-Wave*1.55)};
    }
    for(int I=0;I<Rest.Num();++I){
        FVector V=Rest[I], N=RestNormals[I];
        const double Side=FMath::Abs(V.Y);
        const auto& LimbPose=Sides[V.Y>0.?1:0];
        const auto Rotate=[&](const FQuat& Q,const FVector& Pivot,double Weight){
            if(Weight<=0.) return;
            const double W=FMath::Min(1.,Weight);
            V+=W*(Q.RotateVector(V-Pivot)-(V-Pivot));
            N+=W*(Q.RotateVector(N)-N);
        };
        const double ArmWeight=Arms[I];
        if(V.Z<94. && ArmWeight==0.){
            const auto Upper=LimbPose.Thigh;
            const auto Lower=LimbPose.Shin;
            // The whole boot belongs to its leg, including the outer edge and the toe.
            const FVector Hip(3,0,90),Knee(3,0,50),Ankle(3,0,10);
            Rotate(Lower.Inverse(),Ankle,(19.-V.Z)/10.);
            Rotate(Lower*Upper.Inverse(),Knee,(57.-Rest[I].Z)/15.);
            const double Hem=Rest[I].Z<72.?1.:FMath::Min(1.,Side/10.);
            Rotate(Upper,Hip,Hem*FMath::Clamp((94.-Rest[I].Z)/20.,0.,1.));
        } else if(V.Z>62.){
            Rotate(LimbPose.Forearm,FVector(-1,27,112),ArmWeight*FMath::Clamp((119.-V.Z)/12.,0.,1.));
            Rotate(LimbPose.Arm,FVector(2,0,142),ArmWeight);
            Rotate(HeadTurn,FVector(4,0,153),(Rest[I].Z-146.)/10.);
            Rotate(Spine,FVector(2,0,89),FMath::Max(ArmWeight,(Rest[I].Z-86.)/19.));
        }
        V.Z+=Bob;
        Positions[I]=V;
        Normals[I]=N;
    }
    Avatar->UpdateMeshSection(0,Positions,Normals,TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>());
}
