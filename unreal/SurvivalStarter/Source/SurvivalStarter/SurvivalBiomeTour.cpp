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
    constexpr int32 Warm=32,Frames=144,Span=Warm+Frames;
    const int32 K=TourTick/Span;
    const int32 Frame=TourTick%Span-Warm;
    ++TourTick;
    if(K>=DzHabitat::Count){
        if(TourTick==DzHabitat::Count*Span+24){
            UE_LOG(LogTemp,Display,TEXT("BiomeTour complete frames=576"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Biomes"));
    if(!TourEye.IsValid()){
        IFileManager::Get().MakeDirectory(*Folder,true);
        Wildlife=MakeShared<DzEco::World>();
        Wildlife->seed();
        WildActors.SetNum(DzEco::Population+DzEco::Slots);
        CreateDens();
        TourEye=GetWorld()->SpawnActor<ACameraActor>();
        if(!TourEye.IsValid()){FPlatformMisc::RequestExit(false);return;}
        TourEye->GetCameraComponent()->SetFieldOfView(67.f);
        PC->SetViewTarget(TourEye.Get());
    }
    const int32 Den=DzHabitat::FirstDen+K;
    const int32 Slot=Den*DzEco::Slots;
    auto* Beast=WildActors[Slot].Get();
    if(!Beast){
        Beast=CreateWildActor(Slot);
        if(!Beast){FPlatformMisc::RequestExit(false);return;}
        UE_LOG(LogTemp,Display,TEXT("BiomeTour site=%d species=%d"),K,Beast->Brain.Id);
    }
    const auto Home=Wildlife->dens[Den].home;
    const double T=FMath::Max(Frame,0)/double(Frames-1);
    const double Ease=T*T*(3.-2.*T);
    const auto Place=[&](double X,double Y,double Z){
        X+=Home.x;Y+=Home.y;
        return Valley->ValleyOrigin+FVector(X,Y,DzValley::SurfaceZ(X,Y)+Z);
    };
    const double Foot=Beast->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const double Walk=-225.+440.*T;
    const FVector Site=Place(Walk,0,Foot);
    Beast->SetActorLocationAndRotation(Site,FRotator::ZeroRotator);
    Beast->PoseLegs(Dt,Frame>0?77.f:0.f);
    const double Distance=1360.-Ease*(K==1?1090.:931.);
    const double Pan=(K%2?-1.:1.)*(-.54+T*1.04);
    const FVector Eye=Place(Walk+Distance*FMath::Cos(Pan),Distance*FMath::Sin(Pan),
                            590.*(1.-Ease)+Foot*.83+24.);
    const FVector Focus=Site+FVector(0,0,141.*(1.-Ease)+Foot*.13);
    TourEye->SetActorLocationAndRotation(Eye,(Focus-Eye).Rotation());
    if(Frame>=0){
        const FString File=Folder/FString::Printf(TEXT("grove%04d.png"),K*Frames+Frame);
        FScreenshotRequest::RequestScreenshot(File,false,false);
    }
}
