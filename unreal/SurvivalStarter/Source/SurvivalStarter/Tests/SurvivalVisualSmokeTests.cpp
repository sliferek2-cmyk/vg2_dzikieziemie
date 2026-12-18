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
        const FString Creator=Folder/TEXT("creator.png");
        const FString Gameplay=Folder/TEXT("world.png");
        switch(Phase)
        {
        case 0:
            if(!Pawn->IsCreatingPlayer()) return false;
            if(ReadyAt==0.) ReadyAt=Now+3.;
            if(Now<ReadyAt) return false;
            Capture(Creator);
            Phase=1;
            return false;
        case 1:
            if(!HasCapture(Creator)) return false;
            StartedWorldTime=World->GetTimeSeconds();
            Pawn->EnterWorld();
            ReadyAt=Now+3.;
            Phase=2;
            return false;
        case 2:
            if(Pawn->IsCreatingPlayer() || Pawn->IsInventoryOpen()) return Fail(TEXT("Creator did not close"));
            if(Now<ReadyAt || World->GetTimeSeconds()<StartedWorldTime+1.f) return false;
            Capture(Gameplay);
            Phase=3;
            return false;
        case 3:
            if(!HasCapture(Gameplay)) return false;
            Test->AddInfo(TEXT("Captured creator and resumed standalone game viewport"));
            return true;
        default:
            return Fail(TEXT("Invalid visual test phase"));
        }
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDZWorldVisualSmoke,"DZVisual.World.StartupCapture",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

/** Starts the test only in an actual standalone game with a new capture directory. */
bool FDZWorldVisualSmoke::RunTest(const FString& Parameters)
{
    const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("DZVisual"));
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
