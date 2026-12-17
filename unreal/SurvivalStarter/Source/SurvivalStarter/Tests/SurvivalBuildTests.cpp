#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../SurvivalBuildModel.h"
#include "../SurvivalSceneryModel.h"
#include "../SurvivalInventoryComponent.h"
#include "UObject/UObjectGlobals.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalBuildTransaction,"Survival.Build.Transaction",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Exercises native inventory integration, costs, refunds, and deterministic visuals. */
bool FSurvivalBuildTransaction::RunTest(const FString& Parameters)
{
    using namespace SurvivalBuild;
    auto* Pack=NewObject<USurvivalInventoryComponent>();
    TestFalse(TEXT("No materials"),Pack->CanBuild(Piece::Floor));
    Pack->AddItem(ESurvivalItem::Wood,4);
    TestTrue(TEXT("Can pay wall"),Pack->CanBuild(Piece::Wall));
    TestTrue(TEXT("Paid wall"),Pack->SpendBuild(Piece::Wall));
    TestFalse(TEXT("No second payment"),Pack->SpendBuild(Piece::Wall));
    TestTrue(TEXT("Half refund"),Pack->RefundBuild(Piece::Wall));
    TestEqual(TEXT("Two wood refunded"),Pack->GetWeight(),2000);
    TestEqual(TEXT("Negative grid snap"),Snap(-110.),-200.);
    const auto P=SurvivalScenery::Particle(2,1.0,SurvivalScenery::Effect::Snow);
    TestTrue(TEXT("Particle remains bounded"),P.Z>=-180. && P.Z<=620.);
    return true;
}
#endif
