#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../SurvivalHumanoidMotion.h"
#include "../SurvivalHumanoidRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalHumanoidMotion,"Survival.Humanoid.Motion",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

/** Verify the authored clip mapping and that visual hit time uses the existing harvest clock. */
bool FSurvivalHumanoidMotion::RunTest(const FString& Parameters)
{
    using namespace SurvivalHumanoid;
    using Tool=SurvivalHarvest::Tool;
    using Item=SurvivalInventory::Item;
    TestTrue(TEXT("Walk"),Locomotion(120.,false,false,false)==Clip::Walk);
    TestTrue(TEXT("Crouch overrides sprint"),Locomotion(120.,true,true,false)==Clip::CrouchWalk);
    TestTrue(TEXT("Axe has diagonal right-to-left clip"),Harvest(Tool::Axe)==Clip::AxeRightLeft);
    TestTrue(TEXT("Sword supports up"),Action(Item::WoodenSword,Direction::Up)==Clip::SlashUp);
    TestTrue(TEXT("Bow uses draw rather than slash"),Action(Item::HuntingBow,Direction::Down)==Clip::BowDraw);
    for(const auto T:{Tool::Axe,Tool::Pickaxe,Tool::Hammer}) {
        const double Hit=SurvivalHarvest::ContactTime(T);
        const double Expected=Info(Harvest(T)).Contact/30.;
        TestTrue(TEXT("Contact frame aligns to authoritative clock"),
                 FMath::IsNearlyEqual(HarvestPosition(T,Hit),Expected,1.e-9));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalHumanoidOptional,"Survival.Humanoid.OptionalAssets",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

/** Verify absent optional assets do not replace the default player or create a held tool. */
bool FSurvivalHumanoidOptional::RunTest(const FString& Parameters)
{
    auto* Visual=NewObject<USkeletalMeshComponent>();
    auto* Tool=NewObject<UStaticMeshComponent>();
    TestFalse(TEXT("Empty hand has no model"),SurvivalHumanoid::AttachTool(*Tool,*Visual,SurvivalInventory::Item::None));
    TestFalse(TEXT("Empty held visual hidden"),Tool->IsVisible());
    if(!FPaths::FileExists(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("HumanoidImport.json")))) {
        TMap<FName,TObjectPtr<UAnimSequence>> Clips;
        FString Reason;
        TestFalse(TEXT("Missing optional import is safe"),SurvivalHumanoid::Load(*Visual,Clips,SurvivalAvatar::Profile{},88.,Reason));
        TestTrue(TEXT("Missing import reports reason"),!Reason.IsEmpty());
        TestTrue(TEXT("No animation assignments"),Clips.IsEmpty());
        TestNull(TEXT("No skeletal mesh assigned"),Visual->GetSkeletalMeshAsset());
    } else {
        USkeletalMesh* Previous=nullptr;
        for(int32 Body=0;Body<2;++Body) {
            SurvivalAvatar::Profile Profile;Profile.Set(SurvivalAvatar::Body,Body);
            Profile.Set(SurvivalAvatar::Shoulders,8);
            TMap<FName,TObjectPtr<UAnimSequence>> Clips;
            FString Reason;
            if(!TestTrue(TEXT("Imported body and matching clips load"),SurvivalHumanoid::Load(*Visual,Clips,Profile,88.,Reason))) {
                AddError(Reason);return false;
            }
            auto* Mesh=Visual->GetSkeletalMeshAsset();
            TestNotNull(TEXT("Skeletal mesh"),Mesh);
            if(!Mesh)return false;
            TestTrue(TEXT("Both body choices use distinct assets"),Mesh!=Previous);
            Previous=Mesh;
            TestEqual(TEXT("Only non-procedural channels loaded"),Clips.Num(),20);
            for (const TCHAR* Name : {TEXT("thigh_l"), TEXT("calf_l"), TEXT("foot_l"), TEXT("thigh_r"), TEXT("calf_r"), TEXT("foot_r"),
                TEXT("pelvis"), TEXT("spine_01"), TEXT("spine_02"), TEXT("neck_01"), TEXT("head"),
                TEXT("ball_l"), TEXT("ball_r"), TEXT("middle_01_l"), TEXT("middle_01_r"),
                TEXT("spine_03"), TEXT("upperarm_l"), TEXT("lowerarm_l"), TEXT("hand_l"),
                TEXT("upperarm_r"), TEXT("lowerarm_r"), TEXT("hand_r")}) {
                TestTrue(FString::Printf(TEXT("IK bone %s"), Name), Visual->GetBoneIndex(FName(Name)) != INDEX_NONE);
            }
            TestTrue(TEXT("Right grip bone"),Visual->DoesSocketExist(FName(TEXT("grip_r"))));
            TestTrue(TEXT("Left grip bone"),Visual->DoesSocketExist(FName(TEXT("grip_l"))));
            TestNotNull(TEXT("Imported shoulder morph"),Mesh->FindMorphTarget(FName(TEXT("shoulders_max"))));
        }
    }
    return true;
}
#endif
