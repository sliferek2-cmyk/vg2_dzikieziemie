#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../SurvivalInventoryComponent.h"
#include "UObject/UObjectGlobals.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalStoryFlow,"Survival.Story.FirstChapter",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Validates actual component gates, successful transactions and non-repeatable knowledge unlocks. */
bool FSurvivalStoryFlow::RunTest(const FString& Parameters)
{
    using SurvivalStory::Stage;
    auto* Pack=NewObject<USurvivalInventoryComponent>();
    TestTrue(TEXT("Begin narrative"),Pack->BeginStory());
    TestFalse(TEXT("Recipe initially locked"),Pack->Craft(0));
    TestFalse(TEXT("Construction initially locked"),Pack->SpendBuild(SurvivalBuild::Piece::Floor));
    Pack->TalkToMentor();
    TestTrue(TEXT("Gather active"),Pack->GetStory().GetStage()==Stage::Gather);
    Pack->AddItem(ESurvivalItem::Wood,6);
    Pack->AddItem(ESurvivalItem::Bark,5);
    TestTrue(TEXT("Not complete at 5 bark"),Pack->GetStory().GetStage()==Stage::Gather);
    Pack->AddItem(ESurvivalItem::Bark,1);
    TestTrue(TEXT("Rope unlocked"),Pack->GetStory().GetStage()==Stage::CraftRope);
    TestFalse(TEXT("Cap still locked"),Pack->Craft(3));
    TestTrue(TEXT("Craft rope"),Pack->Craft(0));
    TestTrue(TEXT("Craft cap"),Pack->Craft(3));
    int32 Cap=-1;
    for(int32 I=0;I<SurvivalInventory::Slots;++I) if(Pack->GetSlot(I).Type==SurvivalInventory::Item::Cap) {Cap=I;break;}
    TestFalse(TEXT("Invalid equip"),Pack->Equip(-1));
    TestTrue(TEXT("Still equip objective"),Pack->GetStory().GetStage()==Stage::EquipCap);
    TestTrue(TEXT("Equip cap"),Pack->Equip(Cap));
    TestTrue(TEXT("Build floor paid"),Pack->SpendBuild(SurvivalBuild::Piece::Floor));
    TestTrue(TEXT("Report active"),Pack->GetStory().GetStage()==Stage::Report);
    Pack->TalkToMentor();
    TestTrue(TEXT("Chapter completed"),Pack->GetStory().GetStage()==Stage::Complete);
    const int32 Weight=Pack->GetWeight();
    Pack->TalkToMentor();
    TestEqual(TEXT("No duplicate rewards"),Pack->GetWeight(),Weight);
    TestTrue(TEXT("Advanced study available"),Pack->GetStory().CanLearnRecipe(16));
    TestFalse(TEXT("Not learned automatically"),Pack->GetStory().AllowsRecipe(16));
    TestTrue(TEXT("Learn recipe"),Pack->LearnRecipe(16));
    TestFalse(TEXT("Cannot learn twice"),Pack->LearnRecipe(16));
    TestTrue(TEXT("Advanced learned"),Pack->GetStory().AllowsRecipe(16));
    auto* Free=NewObject<USurvivalInventoryComponent>();
    Free->BeginStory(); TestTrue(TEXT("Sandbox enabled"),Free->EnterSandbox());
    TestFalse(TEXT("Cannot restart story in sandbox"),Free->BeginStory());
    TestTrue(TEXT("Sandbox recipe unlocked"),Free->GetStory().AllowsRecipe(16));
    Free->TalkToMentor();
    TestTrue(TEXT("Sandbox freezes progress"),Free->GetStory().GetStage()==Stage::MeetMentor);
    return true;
}
#endif
