#include "SurvivalCharacter.h"
#include "SurvivalInventoryComponent.h"
#include "SurvivalSceneryActor.h"
#include "SurvivalBrood.h"
#include "SurvivalBiomes.h"
#include "SurvivalEcology.h"
#include "SurvivalValleyModel.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

/** Opt-in single-player camera pass, using real den spawns and fixed-step wildlife poses. */
void ASurvivalCharacter::BiomeTour(float Dt){
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC || !Valley.IsValid() || !bStyleStarted)return;
    if(bStartingStyle){EnterWorld();return;}
    if(FParse::Param(FCommandLine::Get(),TEXT("DZSupplyQA"))){
        if(++TourTick<30)return;
        const int Step=TourTick-30, Rank=Step/84, Phase=Step%84;
        if(Rank>=10){UE_LOG(LogTemp,Display,TEXT("SupplyQA complete"));FPlatformMisc::RequestExit(false);return;}
        const int Zone=DzHabitat::Order[Rank];
        const FVector Base=Valley->ValleyOrigin;
        const auto Stand=[&](double X,double Y){
            const auto Ground=Base+FVector(X,Y,DzValley::SurfaceZ(X,Y));
            FHitResult Floor;
            FCollisionQueryParams Q(SCENE_QUERY_STAT(SupplyProbe),false,this);
            if(!GetWorld()->LineTraceSingleByChannel(Floor,Ground+FVector(0,0,70),Ground-FVector(0,0,90),ECC_Visibility,Q)
               || Floor.ImpactNormal.Z<.72 || FMath::Abs(Floor.ImpactPoint.Z-Ground.Z)>32.)return false;
            const auto Point=Floor.ImpactPoint+FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3.);
            if(GetWorld()->OverlapBlockingTestByChannel(Point,FQuat::Identity,ECC_Pawn,GetCapsuleComponent()->GetCollisionShape(),Q))return false;
            return TeleportTo(Point,FRotator::ZeroRotator,false,false);
        };
        if(Phase==0){
            LocalGoods={};Atlas=false;Workshop=false;
            Wildlife=MakeShared<DzEco::World>();Wildlife->seedHunts();
            WildActors.SetNum(DzEco::Population+DzEco::Slots);
        }
        if(Phase<16 || (Phase>=16 && Phase<32 && LocalGoods.stock[Zone][2]<3)){
            const int Node=Phase%16;
            if(Phase==16)for(int J=0;J<DzLoot::Delay;++J)LocalGoods.tick();
            const auto P=DzLoot::Spot(Zone,Node);
            const int Before=LocalGoods.stock[Zone][Node%2];
            int Trial=0;
            for(;Trial<16;++Trial){
                const double Angle=Trial*UE_PI/4.;
                const double R=Trial<8?135.:205.;
                if(!Stand(P.x+R*FMath::Cos(Angle),P.y+R*FMath::Sin(Angle)))continue;
                GatherLocal();
                if(LocalGoods.stock[Zone][Node%2]>Before)break;
            }
            UE_LOG(LogTemp,Display,TEXT("SupplySite k=%d n=%d pass=%d trial=%d ok=%d"),Zone,Node,Phase/16,Trial,int(Trial<16));
            if(Phase==0 || Phase==8)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("site%d-%d.png"),Zone,Node),false,false);
        }
        if(Phase==32 && LocalGoods.stock[Zone][2]<3){TourTick-=17;return;}
        if(Phase>=32 && Phase<82 && (LocalGoods.stock[Zone][4]<2 || LocalGoods.stock[Zone][3]<4)){
            const int Den=Wildlife->patrols[Zone][4], Id=Den*DzEco::Slots;
            const auto C=DzHabitat::Centre(Zone);
            Stand(C.x-330,C.y);
            Wildlife->spawn(Id);
            auto* Beast=CreateWildActor(Id);
            if(!Beast)return;
            const int Species=Beast->Brain.Id;
            WildDuel=Id;DuelTarget=Beast;WildGroup.join(*Wildlife,Id);
            const int A=LocalGoods.stock[Zone][3],B=LocalGoods.stock[Zone][4];
            for(int J=0;J<5 && DuelTarget.IsValid() && DuelTarget.Get()==Beast;++J)HitMonster(100000.f,FVector::ForwardVector,true);
            UE_LOG(LogTemp,Display,TEXT("SupplyKill k=%d species=%d a=%d b=%d"),Zone,Species,LocalGoods.stock[Zone][3]-A,LocalGoods.stock[Zone][4]-B);
        }
        if(Phase>=82){
            Atlas=true;Workshop=true;RecipeRank=Rank;RecipeChoice=Phase==82?4:6;
            const auto Kind=static_cast<ESurvivalItem>(DzExpedition::Products[Zone][RecipeChoice]);
            const int Before=Inventory->CountItem(Kind);
            MakeRegional();
            UE_LOG(LogTemp,Display,TEXT("SupplyCraft k=%d r=%d ok=%d left=%d,%d,%d,%d,%d"),Zone,RecipeChoice,int(Inventory->CountItem(Kind)>Before),LocalGoods.stock[Zone][0],LocalGoods.stock[Zone][1],LocalGoods.stock[Zone][2],LocalGoods.stock[Zone][3],LocalGoods.stock[Zone][4]);
            if(Inventory->CountItem(Kind)>Before)for(int I=0;I<SurvivalInventory::Slots;++I)if(Inventory->GetSlot(I).Type==DzExpedition::Products[Zone][RecipeChoice]){Inventory->RemoveItem(I,1);break;}
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("craft%d-%d.png"),Zone,RecipeChoice),false,false);
        }
        return;
    }
    constexpr int32 Warm=32,Frames=80,Span=Warm+Frames;
    const int32 Rank=TourTick/Span;
    const int32 Frame=TourTick%Span-Warm;
    ++TourTick;
    if(Rank>=DzHabitat::Count){
        if(TourTick==DzHabitat::Count*Span+24){
            UE_LOG(LogTemp,Display,TEXT("BiomeTour complete frames=800"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Biomes"));
    if(!TourEye.IsValid()){
        IFileManager::Get().MakeDirectory(*Folder,true);
        Wildlife=MakeShared<DzEco::World>();
        Wildlife->seedHunts();
        WildActors.SetNum(DzEco::Population+DzEco::Slots);
        CreateDens();
        TourEye=GetWorld()->SpawnActor<ACameraActor>();
        if(!TourEye.IsValid()){FPlatformMisc::RequestExit(false);return;}
        TourEye->GetCameraComponent()->SetFieldOfView(67.f);
        PC->SetViewTarget(TourEye.Get());
    }
    const int K=DzHabitat::Order[Rank];
    const int32 Den=Wildlife->patrols[K][4];
    const auto& Pack=Wildlife->dens[Den];
    const int32 Slot=Den*DzEco::Slots;
    if(Frame==-Warm){
        for(auto& Weak:WildActors)if(Weak.IsValid()){Weak->Destroy();Weak.Reset();}
        // Start each observation at dawn with a full naturally seeded patrol.
        Wildlife->seedHunts();
        WildAccumulator=0;
        for(int J=0;J<Pack.count;++J){
            auto* Beast=CreateWildActor(Slot+J);
            if(!Beast){FPlatformMisc::RequestExit(false);return;}
            UE_LOG(LogTemp,Display,TEXT("Hunt rank=%d site=%d species=%d level=%d group=%d"),Rank,K,Beast->Brain.Id,Beast->Brain.Level,Pack.count);
        }
    }
    WildAccumulator+=Dt;
    while(WildAccumulator>=DzEco::Step){
        Wildlife->tick(10.f);
        WildAccumulator-=DzEco::Step;
    }
    FVector Mean=FVector::ZeroVector;
    for(int J=0;J<Pack.count;++J){
        auto* Beast=WildActors[Slot+J].Get();
        if(!Beast)return;
        const auto& A=Wildlife->animals[Slot+J];
        const double Foot=Beast->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        const auto Goal=WildSite(A.pos)+FVector(0,0,Foot);
        const auto Facing=FVector(A.heading.x,A.heading.y,0).Rotation();
        Beast->SetActorLocationAndRotation(FMath::VInterpTo(Beast->GetActorLocation(),Goal,Dt,13.f),
            FMath::RInterpTo(Beast->GetActorRotation(),Facing,Dt,10.f));
        Beast->Brain=A.brain;
        Beast->PoseLegs(Dt,A.stride);
        Mean+=Beast->GetActorLocation();
    }
    Mean/=double(Pack.count);
    const double T=FMath::Max(Frame,0)/double(Frames-1);
    const double Ease=T*T*(3.-2.*T);
    const double Range=1100.-Ease*(Pack.count==1?620.:390.);
    const double Pan=-.46+.94*T;
    const auto Eye=Mean+FVector(Range*FMath::Cos(Pan),Range*FMath::Sin(Pan),490.-Ease*386.);
    const auto Focus=Mean+FVector(0,0,94.-Ease*68.);
    TourEye->SetActorLocationAndRotation(Eye,(Focus-Eye).Rotation());
    if(Frame>=0){
        const FString File=Folder/FString::Printf(TEXT("grove%04d.png"),Rank*Frames+Frame);
        FScreenshotRequest::RequestScreenshot(File,false,false);
    }
}
