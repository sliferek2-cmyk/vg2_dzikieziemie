#include "SurvivalCharacter.h"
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
