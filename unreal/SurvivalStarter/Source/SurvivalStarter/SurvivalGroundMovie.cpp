#include "SurvivalCharacter.h"
#include "SurvivalBrood.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace DzGroundMovie {
/** The same solid geometry participates in the capsule and ragdoll queries. */
static void Arena(AActor* Owner,FVector Base){
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto Block=[&](FVector Offset,FVector Size){
        auto* Part=NewObject<UStaticMeshComponent>(Owner);
        Part->SetStaticMesh(Cube);Part->SetCollisionProfileName(TEXT("BlockAll"));
        Part->SetWorldLocation(Base+Offset);Part->SetWorldScale3D(Size/100.);
        Part->RegisterComponent();
    };
    Block(FVector(0,0,-12),FVector(1800,1800,24));
    Block(FVector(-136,0,38),FVector(24,240,76));
    for(int Side:{-1,1})Block(FVector(-44,Side*108,24),FVector(180,24,48));
}
/** Use a fixed perspective for both takes and leave room for the backward impulse. */
static void View(APlayerController* PC,FVector Base){
    const FVector Eye=Base+FVector(152,-550,474);
    auto* Camera=PC->GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(),Eye,
        (Base+FVector(83,0,65)-Eye).Rotation());
    if(!Camera)return;
    Camera->GetCameraComponent()->SetFieldOfView(57);
    PC->SetViewTarget(Camera);
    if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
}
/** Position the red player and three guards with a different victim each take. */
static ASurvivalBrood* Spawn(UWorld* World,FVector Base,int Rank,int Victim){
    const FVector Offset=Rank==Victim?FVector(0,0,94):
        (Rank==3 || Rank==1)?FVector(102,0,94):FVector(Rank?180:260,Rank?160:-100,94);
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Actor=World->SpawnActor<ASurvivalBrood>(ASurvivalBrood::StaticClass(),Base+Offset,
        (-Offset).GetSafeNormal2D().Rotation(),Params);
    if(!Actor || !Actor->ConfigureSentinel(Rank))return nullptr;
    Actor->MovieStep=true;
    if(Rank==Victim)Actor->SetActorRotation(FRotator::ZeroRotator);
    return Actor;
}
}
/** Opt-in UE replay. Input timings are scripted, but contacts must succeed to export. */
void ASurvivalCharacter::GroundMovie()
{
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC)return;
    const FVector Base(0,0,45000);
    const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("GroundMovie"));
    if(GroundFrame==0){
        FApp::SetFixedDeltaTime(.02);FApp::SetUseFixedTimeStep(true);
        GetCharacterMovement()->DisableMovement();
        SetActorEnableCollision(false);
        IFileManager::Get().MakeDirectory(*Folder,true);
    }
    if(GroundFrame==1){
        // Keep floor and walls independent of the hidden controller's collision settings.
        auto* Stage=GetWorld()->SpawnActor<AActor>();
        if(!Stage){FPlatformMisc::RequestExit(false);return;}
        DzGroundMovie::Arena(Stage,Base);
        DzGroundMovie::View(PC,Base);
    }
    const int32 Frame=GroundFrame++-75;
    if(Frame<0)return;
    if(Frame>=400){if(Frame>=406)FPlatformMisc::RequestExit(false);return;}
    const int32 K=Frame%200,Victim=Frame<200?3:1;
    if(!K){
        MovieEnergy=60;
        for(int I=0;I<4;I++){
            if(MovieFighters[I].IsValid())MovieFighters[I]->Destroy();
            MovieFighters[I]=DzGroundMovie::Spawn(GetWorld(),Base,I,Victim);
        }
    }
    for(auto& Fighter:MovieFighters)if(!Fighter.IsValid()){
        UE_LOG(LogTemp,Error,TEXT("GroundMovie missing fighter"));FPlatformMisc::RequestExit(false);return;
    }
    auto* Body=MovieFighters[Victim].Get();
    auto* Foe=MovieFighters[4-Victim].Get();
    // Flanking sentinels keep circling while the active pair resolve the strike.
    for(int I:{0,2}){
        auto* Wing=MovieFighters[I].Get();
        const double Side=I==0?-1.:1.;
        const double Phase=K*.035+I;
        const FVector Spot=Base+FVector((I==0?260:180)+28*FMath::Cos(Phase),Side*((I==0?100:160)+14*FMath::Sin(Phase)),94);
        Wing->AddMovementInput((Spot-Wing->GetActorLocation()).GetSafeNormal2D(),.23f,true);
        Wing->SetActorRotation((MovieFighters[3]->GetActorLocation()-Wing->GetActorLocation()).GetSafeNormal2D().Rotation());
        Wing->Sentinel.tick(.02f,Wing->Brain,float(Wing->GetVelocity().Size2D()));
    }
    auto& Guard=Body->GroundGuard;
    auto& Assault=Foe->Sentinel.assault;
    Assault.extension=FMath::Clamp(1.f-FMath::Abs(K-32)/12.f,0.f,1.f);
    if(K==32)Body->KnockDown(true,102,FVector(-1,0,0));
    if(K==64 && Victim==3)Body->SelectRoll(*Body,false);
    const bool Trapped=Body->RollRoute==DzPlayerFall::Route::Blocked;
    if(Victim==3)Guard.prepare(.02f,Trapped,true,K>=69,MovieEnergy);
    Assault.execution=FMath::Clamp(FMath::Min((K-68)/40.f,(129-K)/21.f),0.f,1.f);
    auto& Energy=Victim==3?MovieEnergy:Body->Sentinel.energy;
    if(K==108){
        const auto D=Foe->GetActorRotation().UnrotateVector(Body->PhysicalHip()-Foe->GetActorLocation());
        const bool Contact=Body->Prone.finish(DzFinish::Cut::Down,{float(D.X),float(D.Y),float(D.Z),true});
        UE_LOG(LogTemp,Display,TEXT("GroundMovie role=%d trapped=%d contact=%d lift=%.2f target=(%.1f,%.1f,%.1f)"),Victim,int(Trapped),int(Contact),Guard.lift,D.X,D.Y,D.Z);
        if(Guard.block(Contact,Trapped,1,Energy))
            UE_LOG(LogTemp,Display,TEXT("GroundMovie BLOCK %d"),Victim);
    }
    if(K>=108 && K<149 && Guard.age>=0){
        const bool Before=Guard.spent;
        TickGroundKick(Body,Foe,.02f,K==113,Energy);
        if(!Before && Guard.spent)Foe->Sentinel.recoil=.62f;
    }
    if(K==142 && Guard.spent && Foe->GetActorLocation().X-Base.X>145)
        UE_LOG(LogTemp,Display,TEXT("GroundMovie PUSH %d"),Victim);
    Foe->Sentinel.recoil=FMath::Max(0.f,Foe->Sentinel.recoil-.024f);
    for(auto& Fighter:MovieFighters)if(Fighter->Prone.remaining<=0)Fighter->PoseLegs(.02f);
    if(Frame%2==0){
        const FString Name=Folder/FString::Printf(TEXT("take%04d.png"),Frame/2);
        FScreenshotRequest::RequestScreenshot(Name,false,false);
    }
}
