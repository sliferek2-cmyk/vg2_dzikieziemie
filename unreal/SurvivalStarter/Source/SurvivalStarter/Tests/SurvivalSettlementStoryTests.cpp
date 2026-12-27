#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../SurvivalWorldModel.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalSettlementStory,"Survival.Story.SettlementTransactions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Exercise the same authoritative settlement adapter the game calls; no fake item rewards. */
bool FSurvivalSettlementStory::RunTest(const FString& Parameters)
{
    using namespace DzWorld;
    using SurvivalStory::Stage;
    // Load a bounded chapter-III fixture through the actual checkpoint reader.
    Snapshot Seed;
    Seed.Story.Begin();
    Stream Fixture;
    if(!TestTrue(TEXT("Encode fixture"),Seed.Save(Fixture))) return false;
    // Current saves include the version and builder kit before the player.
    constexpr int StepOffset=2+2*SurvivalInventory::Slots+SurvivalEquipment::Slots+2;
    if(!TestTrue(TEXT("Builder kit field present"),Fixture.Words[0]>=4))return false;
    Fixture.Words[StepOffset]=static_cast<int>(Stage::PrepareStorage);
    Fixture.Words[StepOffset+1+SurvivalStory::HammerRecipe]=1;
    Fixture.Reading=true;
    Snapshot S;
    if(!TestTrue(TEXT("Restore chapter III fixture"),S.Save(Fixture))) return false;
    auto& T=S.Village;
    auto& Q=S.Story;
    Sites B;
    S.Pack.Add(Item::Wood,1);
    TestFalse(TEXT("Reject missing storage"),T.ApplyForStory(Action::Deposit,3,S.Pack,B,Q));
    TestFalse(TEXT("No station no progress"),T.ObserveStory(Q,B));
    B.Add(Piece::Storage); B.Add(Piece::Workshop);
    TestTrue(TEXT("Observe paid storage"),T.ObserveStory(Q,B));
    TestTrue(TEXT("Deposit actual log"),T.ApplyForStory(Action::Deposit,3,S.Pack,B,Q));
    TestTrue(TEXT("Queue actual log"),T.ApplyForStory(Action::Mill,3,S.Pack,B,Q));
    TestFalse(TEXT("No free production"),T.ApplyForStory(Action::Mill,3,S.Pack,B,Q));
    for(int I=0;I<12;++I) T.Tick(B,false);
    TestEqual(TEXT("Two produced boards"),T.Boards,2);
    B.Add(Piece::Bed);
    TestTrue(TEXT("Observe housing"),T.ObserveStory(Q,B));
    TestFalse(TEXT("No untrained resident"),T.ObserveStory(Q,B));
    S.Pack.Add(Item::Food,4);
    for(int I=0;I<4;++I) TestTrue(TEXT("Deposit ration"),T.ApplyForStory(Action::Deposit,1,S.Pack,B,Q));
    TestTrue(TEXT("Paid recruitment"),T.ApplyForStory(Action::Recruit,1,S.Pack,B,Q));
    for(int I=0;I<29;++I) T.Tick(B,false);
    TestFalse(TEXT("Not trained yet"),T.ObserveStory(Q,B));
    T.Tick(B,false);
    TestTrue(TEXT("Resident trained"),T.ObserveStory(Q,B));
    TestTrue(TEXT("Assign without a well"),T.ApplyForStory(Action::Assign,1,S.Pack,B,Q));
    TestTrue(TEXT("Missing station blocks lesson"),Q.GetStage()==Stage::AssignResident);
    B.Add(Piece::Field);
    TestTrue(TEXT("Assign available field"),T.ApplyForStory(Action::Assign,1,S.Pack,B,Q));
    B.Add(Piece::Market);
    TestTrue(TEXT("Observe market"),T.ObserveStory(Q,B));
    TestFalse(TEXT("No free purchase"),T.ApplyForStory(Action::Buy,1,S.Pack,B,Q));
    TestTrue(TEXT("Sell board 1"),T.ApplyForStory(Action::Sell,1,S.Pack,B,Q));
    TestTrue(TEXT("Still needs coins"),Q.GetStage()==Stage::SellBoards);
    TestTrue(TEXT("Sell board 2"),T.ApplyForStory(Action::Sell,1,S.Pack,B,Q));
    TestTrue(TEXT("Purchase food"),T.ApplyForStory(Action::Buy,1,S.Pack,B,Q));
    TestEqual(TEXT("Remaining coins"),T.Coins,1);
    S.Pack.Add(Item::CopperOre,2);
    TestTrue(TEXT("Real holdings advance expedition"),Q.ObserveGathering(S.Pack));
    TestTrue(TEXT("Mentor completes chapter"),Q.Talk(S.Pack));
    TestFalse(TEXT("No repeated reward"),Q.Talk(S.Pack));
    TestTrue(TEXT("Terminal chapter"),Q.GetStage()==Stage::ChapterThreeComplete);
    return true;
}
#endif
