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
    TestTrue(TEXT("Second chapter starts"),Pack->GetStory().GetStage()==Stage::LearnHammer);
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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalStoryChapterTwo,"Survival.Story.SecondChapter",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Drives actual inventory transactions, including rejected equipment and construction. */
bool FSurvivalStoryChapterTwo::RunTest(const FString& Parameters)
{
    using SurvivalStory::Stage;
    using SurvivalStory::HammerRecipe;
    using SurvivalBuild::Piece;
    auto* Pack=NewObject<USurvivalInventoryComponent>();
    if(!TestTrue(TEXT("Begin"),Pack->BeginStory())) return false;
    Pack->TalkToMentor();
    Pack->AddItem(ESurvivalItem::Wood,6);Pack->AddItem(ESurvivalItem::Bark,6);
    if(!TestTrue(TEXT("Craft tutorial rope"),Pack->Craft(0)) ||
       !TestTrue(TEXT("Craft tutorial cap"),Pack->Craft(3))) return false;
    int32 Cap=-1;
    for(int32 I=0;I<SurvivalInventory::Slots;++I)
        if(Pack->GetSlot(I).Type==SurvivalInventory::Item::Cap) Cap=I;
    if(!TestTrue(TEXT("Equip tutorial cap"),Pack->Equip(Cap)) ||
       !TestTrue(TEXT("Pay for floor"),Pack->SpendBuild(Piece::Floor))) return false;
    Pack->TalkToMentor();Pack->TalkToMentor();
    TestTrue(TEXT("Chapter II lesson"),Pack->GetStory().GetStage()==Stage::LearnHammer);
    TestFalse(TEXT("Cannot craft before study"),Pack->Craft(HammerRecipe));
    TestTrue(TEXT("Learn hammer"),Pack->LearnRecipe(HammerRecipe));
    TestFalse(TEXT("No repeat study"),Pack->LearnRecipe(HammerRecipe));
    TestFalse(TEXT("Missing ingredients"),Pack->Craft(HammerRecipe));
    Pack->AddItem(ESurvivalItem::Stone,2);Pack->AddItem(ESurvivalItem::Branch,1);
    if(!TestTrue(TEXT("Craft another rope"),Pack->Craft(0)) ||
       !TestTrue(TEXT("Craft hammer"),Pack->Craft(HammerRecipe))) return false;
    int32 Hammer=-1;
    for(int32 I=0;I<SurvivalInventory::Slots;++I)
        if(Pack->GetSlot(I).Type==SurvivalInventory::Item::StoneHammer) Hammer=I;
    TestFalse(TEXT("Wrong slot fails"),Pack->EquipTo(Hammer,static_cast<int32>(SurvivalEquipment::Slot::Head)));
    TestTrue(TEXT("Equip objective unchanged"),Pack->GetStory().GetStage()==Stage::EquipHammer);
    if(!TestTrue(TEXT("Equip utility"),Pack->Equip(Hammer))) return false;
    TestFalse(TEXT("Workshop materials missing"),Pack->SpendBuild(Piece::Workshop));
    Pack->AddItem(ESurvivalItem::Wood,5);Pack->AddItem(ESurvivalItem::Stone,4);
    if(!TestTrue(TEXT("Pay workshop cost"),Pack->SpendBuild(Piece::Workshop))) return false;
    TestTrue(TEXT("Report active"),Pack->GetStory().GetStage()==Stage::ReportWorkshop);
    const int32 Weight=Pack->GetWeight();
    Pack->TalkToMentor();
    TestTrue(TEXT("Second chapter finished"),Pack->GetStory().GetStage()==Stage::ChapterTwoComplete);
    Pack->TalkToMentor();
    TestTrue(TEXT("Third chapter begins"),Pack->GetStory().GetStage()==Stage::PrepareStorage);
    TestEqual(TEXT("Mentor grants no duplicate items"),Pack->GetWeight(),Weight);
    return true;
}
#endif


