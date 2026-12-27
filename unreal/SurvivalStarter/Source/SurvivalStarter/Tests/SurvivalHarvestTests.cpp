#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../SurvivalHarvestModel.h"
#include "../SurvivalInventoryComponent.h"
#include "UObject/UObjectGlobals.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalHarvestLifecycle,"Survival.Harvest.Lifecycle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Runs the native model using the actual UObject inventory adapter; no map asset required. */
bool FSurvivalHarvestLifecycle::RunTest(const FString& Parameters)
{
    using namespace SurvivalHarvest;
    Node Rock(Kind::Rock);
    auto* Backpack=NewObject<USurvivalInventoryComponent>();
    TestTrue(TEXT("Wrong tool rejected"),Rock.Strike(Tool::Axe)==Result::WrongTool);
    for(int32 I=0;I<3;++I) Rock.Strike(Tool::Pickaxe);
    TestTrue(TEXT("Before settling no loot"),Backpack->CollectHarvest(Rock)==Result::Wait);
    Rock.Advance(SettleSeconds);
    TestTrue(TEXT("Nine stones received"),Backpack->CollectHarvest(Rock)==Result::Collected);
    TestEqual(TEXT("Clay collected"),Backpack->CountItem(ESurvivalItem::Clay),3);
    TestEqual(TEXT("Stone and clay mass"),Backpack->GetWeight(),9*1500+3*600);
    TestTrue(TEXT("No duplicate"),Backpack->CollectHarvest(Rock)==Result::Empty);
    Rock.Advance(RockRegrow);
    TestTrue(TEXT("Rock regenerated"),Rock.GetPhase()==Phase::Standing);
    Node Tree;
    for(int32 I=0;I<3;++I) Tree.Strike(Tool::Axe);
    Tree.Advance(SettleSeconds);
    for(int32 I=0;I<3;++I) Tree.Strike(Tool::Axe);
    TestTrue(TEXT("Tree bundle"),Backpack->CollectHarvest(Tree)==Result::Collected);
    TestEqual(TEXT("Stone, clay and timber mass"),Backpack->GetWeight(),15300+5400);
    return true;
}
#endif
