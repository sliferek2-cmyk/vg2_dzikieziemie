#include "InputKeyEventArgs.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"
#include "../SurvivalCharacter.h"
#include "../SurvivalGameMode.h"

/** Waits for real rendered frames, captures the creator, accepts it, then captures the live world. */
class FDZWorldVisualCommand final : public IAutomationLatentCommand
{
    FAutomationTestBase* Test;
    const FString Folder;
    const double Deadline=FPlatformTime::Seconds()+120.;
    double ReadyAt=0.;
    float StartedWorldTime=0.f;
    int32 Phase=0;

    /** Fails explicitly instead of treating a missing world or screenshot as a successful test. */
    bool Fail(const TCHAR* Message)
    {
        Test->AddError(Message);
        return true;
    }

    /** Captures only the game viewport to a fresh absolute PNG path, never the Windows desktop. */
    void Capture(const FString& Filename)
    {
        FScreenshotRequest::RequestScreenshot(Filename,true,false,false,FIntRect(),true);
    }

    /** Waits until Unreal finishes its screenshot request and creates a nonempty PNG. */
    bool HasCapture(const FString& Filename) const
    {
        return !FScreenshotRequest::IsScreenshotRequested() && IFileManager::Get().FileSize(*Filename)>0;
    }

public:
    /** Initializes a fresh output directory and a wall-clock timeout valid even in paused gameplay. */
    FDZWorldVisualCommand(FAutomationTestBase* InTest,const FString& InFolder)
        : Test(InTest), Folder(InFolder) {}

    /** Drives the same creator acceptance action as Enter and waits for simulated world time. */
    bool Update() override
    {
        const double Now=FPlatformTime::Seconds();
        if(Now>Deadline) return Fail(TEXT("Timed out waiting for actual game viewport, creator or screenshots"));
        UGameViewportClient* Viewport=GEngine?GEngine->GameViewport:nullptr;
        UWorld* World=Viewport?Viewport->GetWorld():nullptr;
        if(!World || World->WorldType!=EWorldType::Game || !Viewport->Viewport) return false;
        APlayerController* PC=World->GetFirstPlayerController();
        auto* Pawn=PC?Cast<ASurvivalCharacter>(PC->GetPawn()):nullptr;
        if(!Pawn || !World->HasBegunPlay()) return false;
        if(!World->GetAuthGameMode<ASurvivalGameMode>()) return Fail(TEXT("Unexpected game mode"));
        if(FScreenshotRequest::IsScreenshotRequested())return false;
        if(!Phase){if(!Pawn->IsCreatingPlayer())return false; Pawn->EnterWorld();Phase=1;return false;}
        if(Pawn->IsCreatingPlayer())return false;
        PC->SetControlRotation(FRotator(Phase>289?-17:-11,Phase>64 && Phase<281?65.:0.,0));
        auto Press=[&](FKey K){
            PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,K,IE_Pressed,1.f,false,0));
            PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,K,IE_Released,0.f,false,0));
        };
        if(Phase==15) Press(EKeys::F10);
        if(Phase==41) Press(EKeys::F8);
        if(Phase==46 || Phase==282) Press(EKeys::E);
        if(Phase==66 || Phase==96) Press(EKeys::O);
        if(Phase==283) Press(EKeys::F9); if(Phase==285) Press(EKeys::L);
        if(Phase==287) {Press(EKeys::F10);Pawn->ToggleBuild();}
        if(Phase==312) Pawn->PlaceBuild();
        if(Phase>=20 && Phase<63)Pawn->AddMovementInput(FVector::ForwardVector,.4f);
        if(Phase==34 || Phase==63 || Phase==94 || Phase==278 || Phase==308 || Phase==328){
            UE_LOG(LogTemp,Display,TEXT("Demo %d ride %d walk %d build %d"),Phase,Pawn->RidingDemo,Pawn->WalkDemo,Pawn->IsBuildMode());
            Capture(Folder/FString::Printf(TEXT("demo%d.png"),Phase));
        }
        return ++Phase>333;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDZWorldVisualSmoke,"DZVisual.World.StartupCapture",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

/** Starts the test only in an actual standalone game with a new capture directory. */
bool FDZWorldVisualSmoke::RunTest(const FString& Parameters)
{
    const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("DemoFrames"));
    if(IFileManager::Get().FileExists(*(Folder/TEXT("creator.png"))) ||
       IFileManager::Get().FileExists(*(Folder/TEXT("world.png"))))
    {
        AddError(TEXT("Refusing to reuse stale visual captures"));
        return false;
    }
    if(!IFileManager::Get().MakeDirectory(*Folder,true))
    {
        AddError(TEXT("Could not create visual capture directory"));
        return false;
    }
    ADD_LATENT_AUTOMATION_COMMAND(FDZWorldVisualCommand(this,Folder));
    return true;
}
#endif
