#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../SurvivalArt.h"
#include "Engine/Texture2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UObjectGlobals.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalImportedArt,"Survival.Art.ImportedAssets",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Validates the actual UE-imported materials, inventory icons and mesh binding. */
bool FSurvivalImportedArt::RunTest(const FString& Parameters)
{
    const TCHAR* Surfaces[]={TEXT("Bark"),TEXT("Leaves"),TEXT("Stone"),TEXT("IronOre"),TEXT("CopperOre"),
        TEXT("Grass"),TEXT("Ground"),TEXT("Timber"),TEXT("StoneWall"),TEXT("Leather"),TEXT("Cloth"),
        TEXT("Steel"),TEXT("Berry"),TEXT("Water"),TEXT("Snow"),TEXT("Rain"),TEXT("Wind")};
    for(const TCHAR* Surface:Surfaces)
        TestNotNull(FString::Printf(TEXT("Material %s"),Surface),SurvivalArt::Find(Surface));
    auto* AvatarPreview=SurvivalArt::Find(TEXT("AvatarPreviewV2"));
    if(TestNotNull(TEXT("Dedicated avatar preview shader"),AvatarPreview))
        TestTrue(TEXT("Preview shading is independent of scene lighting"),
                 AvatarPreview->GetShadingModels().HasShadingModel(MSM_Unlit));
    for(int32 ID=1;ID<=34;++ID) {
        const FString Path=FString::Printf(TEXT("/Game/SurvivalArt/Textures/T_Icon_%d.T_Icon_%d"),ID,ID);
        TestNotNull(FString::Printf(TEXT("Icon %d"),ID),LoadObject<UTexture2D>(nullptr,*Path,nullptr,LOAD_NoWarn));
    }
    auto* Mesh=NewObject<UStaticMeshComponent>();
    Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    TestTrue(TEXT("Material applied"),SurvivalArt::Apply(*Mesh,TEXT("Timber")));
    TestTrue(TEXT("Correct material"),Mesh->GetMaterial(0)==SurvivalArt::Find(TEXT("Timber")));
    TestFalse(TEXT("Unknown material safely ignored"),SurvivalArt::Apply(*Mesh,TEXT("NonexistentTestMaterial")));
    TestTrue(TEXT("Previous unchanged"),Mesh->GetMaterial(0)==SurvivalArt::Find(TEXT("Timber")));
    TestFalse(TEXT("Invalid index"),SurvivalArt::Apply(*Mesh,TEXT("Stone"),-1));
    return true;
}
#endif
