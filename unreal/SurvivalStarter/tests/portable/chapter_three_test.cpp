#include "chapter_fixture.h"
#include "../../Source/SurvivalStarter/SurvivalWorldModel.h"
#include <cassert>
#include <iostream>

using namespace DzWorld;
using SurvivalStory::Stage;
using SurvivalStory::HammerRecipe;

/** Locate the correct inventory stack for real equip operations. */
static int Find(const Snapshot& S,Item Type) {
    for(int I=0;I<SurvivalInventory::Slots;++I) if(S.Pack.Get(I).Type==Type) return I;
    return -1;
}
/** Reconstruct station counts from persisted paid world records. */
static Sites Stations(const Snapshot& S) {
    Sites B;
    for(const auto& R:S.Objects[0]) B.Add(static_cast<Piece>(R.Type));
    return B;
}
/** Pay a complete construction recipe and record its actual world placement. */
static bool Place(Snapshot& S,Piece P) {
    if(!S.Story.AllowsBuild() || !SurvivalBuild::Spend(S.Pack,P)) return false;
    Record R; R.Type=static_cast<int>(P);S.Objects[0].push_back(R);
    S.Story.Built(P);return true;
}
/** Supply test materials through the inventory's actual capacity and stack checks. */
static void Add(Snapshot& S,Item Type,int Count) {assert(S.Pack.Add(Type,Count)==Count);}
/** An authentic completed Chapter II with a paid floor and workshop. */
static Snapshot FinishTwo() {
    Snapshot S; auto& Q=S.Story;
    assert(Q.Begin() && Q.Talk(S.Pack));
    Add(S,Item::Wood,6);Add(S,Item::Bark,6);
    assert(Q.ObserveGathering(S.Pack));
    assert(SurvivalEquipment::Craft(S.Pack,0) && Q.Crafted(0));
    assert(SurvivalEquipment::Craft(S.Pack,3) && Q.Crafted(3));
    assert(S.Gear.Equip(S.Pack,Find(S,Item::Cap)) && Q.Equipped(Item::Cap));
    assert(Place(S,Piece::Floor) && Q.Talk(S.Pack) && Q.Talk(S.Pack));
    assert(Q.LearnRecipe(HammerRecipe));
    Add(S,Item::Stone,2);Add(S,Item::Branch,1);
    assert(SurvivalEquipment::Craft(S.Pack,0) && SurvivalEquipment::Craft(S.Pack,HammerRecipe) && Q.Crafted(HammerRecipe));
    assert(S.Gear.Equip(S.Pack,Find(S,Item::StoneHammer)) && Q.Equipped(Item::StoneHammer));
    Add(S,Item::Wood,5);Add(S,Item::Stone,4);
    assert(Place(S,Piece::Workshop) && Q.Talk(S.Pack) && Q.GetStage()==Stage::ChapterTwoComplete);
    return S;
}
/** Save and load using the actual checkpoint version and check byte-equivalent words. */
static Snapshot Restart(Snapshot S,int Version) {
    auto Legacy=LegacyChapter(S,Version);
    Snapshot Migrated;
    assert(Migrated.Save(Legacy) && Migrated.BuilderKit);
    S.BuilderKit=true;
    DzWorld::Stream Bytes,Expected,Rewrite;
    assert(S.Save(Expected) && Migrated.Save(Bytes) && Bytes.Words==Expected.Words);
    Bytes.Reading=true;
    Snapshot Restored;
    assert(Restored.Save(Bytes) && Restored.Save(Rewrite) && Rewrite.Words==Bytes.Words);
    return Restored;
}
/** Execute a real shared-town transaction using only the player's pack and story. */
static bool Command(Snapshot& S,Action A,Item Type=Item::Food) {
    return S.Village.ApplyForStory(A,static_cast<int>(Type),S.Pack,Stations(S),S.Story);
}
/** Poll the same current facts used by the authority's settlement tick. */
static bool Observe(Snapshot& S) {return S.Village.ObserveStory(S.Story,Stations(S));}
/** Advance actual settlement simulation; no direct modification of recruitment or output counters. */
static void Tick(Snapshot& S,int Seconds) {
    for(int I=0;I<Seconds;++I) S.Village.Tick(Stations(S),false);
}
/** Full progression through failed transactions, paid buildings, timed jobs, trade and real mining. */
static void Campaign() {
    auto S=Restart(FinishTwo(),2);auto& Q=S.Story;auto& T=S.Village;
    assert(Q.Talk(S.Pack) && Q.GetStage()==Stage::PrepareStorage);
    assert(!Observe(S) && !Command(S,Action::Deposit,Item::Wood));
    Add(S,Item::Wood,7);Add(S,Item::Stone,2);
    assert(Place(S,Piece::Storage) && Observe(S) && Q.GetStage()==Stage::DepositWood);
    S=Restart(S,3);
    assert(!Command(S,Action::Deposit,Item::Wood));
    Add(S,Item::Food,4);assert(Command(S,Action::Deposit,Item::Food));
    assert(Q.GetStage()==Stage::DepositWood);
    Add(S,Item::Wood,1);assert(Command(S,Action::Deposit,Item::Wood));
    assert(Q.GetStage()==Stage::QueueBoards && T.Stock[3]==1);
    assert(Command(S,Action::Mill) && Q.GetStage()==Stage::PrepareHousing && T.MillJobs==1);
    assert(!Command(S,Action::Mill));
    Tick(S,6);S=Restart(S,3);Tick(S,6);assert(T.Boards==2 && !T.MillJobs);
    assert(!Observe(S));
    Add(S,Item::Wood,3);Add(S,Item::Bark,2);
    assert(Place(S,Piece::Bed) && Observe(S) && Q.GetStage()==Stage::RecruitResident);
    assert(!Observe(S) && !Command(S,Action::Recruit));
    for(int I=0;I<3;++I) assert(Command(S,Action::Deposit,Item::Food));
    assert(Command(S,Action::Recruit) && T.Training==30 && T.Workers==0);
    assert(!Command(S,Action::Recruit) && !Command(S,Action::Assign));
    Tick(S,15);S=Restart(S,3);Tick(S,14);
    assert(T.Training==1 && !Observe(S));Tick(S,1);
    assert(Observe(S) && Q.GetStage()==Stage::AssignResident && T.Workers==1);
    assert(Command(S,Action::Assign) && T.Role==1 && Q.GetStage()==Stage::AssignResident); // no well
    Add(S,Item::Wood,2);assert(Place(S,Piece::Field));
    assert(Command(S,Action::Assign) && T.Role==2 && Q.GetStage()==Stage::PrepareMarket);
    // Verify the actual resident operates the field; no extra rewards from the quest.
    Add(S,Item::Food,1);assert(Command(S,Action::Deposit,Item::Food));
    Tick(S,20);assert(T.Crop==1 && T.Stock[1]==0);
    assert(!Observe(S) && !Command(S,Action::Sell));
    Add(S,Item::Wood,5);Add(S,Item::Stone,2);
    assert(Place(S,Piece::Market) && Observe(S) && Q.GetStage()==Stage::SellBoards);
    assert(!Command(S,Action::Buy));
    assert(Command(S,Action::Sell) && T.Coins==2 && Q.GetStage()==Stage::SellBoards);
    S=Restart(S,3);
    assert(Command(S,Action::Sell) && T.Coins==4 && Q.GetStage()==Stage::BuyFood);
    assert(!Command(S,Action::Sell));
    assert(Command(S,Action::Buy) && T.Coins==1 && T.Stock[1]==1 && Q.GetStage()==Stage::ExpeditionOre);
    assert(!Command(S,Action::Buy));
    S=Restart(S,3);
    assert(!Q.ObserveGathering(S.Pack));
    SurvivalHarvest::Node Ore(SurvivalHarvest::Kind::Iron);
    assert(Ore.Strike(SurvivalHarvest::Tool::Axe)==SurvivalHarvest::Result::WrongTool);
    for(int I=0;I<SurvivalHarvest::Hits;++I) Ore.Strike(SurvivalHarvest::Tool::Pickaxe);
    Ore.Advance(SurvivalHarvest::SettleSeconds);
    assert(Ore.Collect(S.Pack)==SurvivalHarvest::Result::Collected);
    assert(Q.ObserveGathering(S.Pack) && Q.GetStage()==Stage::ReportSettlement);
    assert(Ore.Collect(S.Pack)==SurvivalHarvest::Result::Empty && !Q.ObserveGathering(S.Pack));
    const int Mass=T.Mass()+S.Pack.Weight()+S.Gear.Weight();
    assert(Q.Talk(S.Pack) && Q.GetStage()==Stage::ChapterThreeComplete);
    assert(!Q.Talk(S.Pack) && Mass==T.Mass()+S.Pack.Weight()+S.Gear.Weight());
    S=Restart(S,3);
    for(int I=14;I<25;++I) assert(Q.Completed(static_cast<Stage>(I)));
}
/** Existing settlement counts for shared buildings/residents; only the acting player gets transaction credit. */
static void SharedAndSandbox() {
    auto S=FinishTwo();auto Other=FinishTwo();
    assert(S.Story.Talk(S.Pack) && Other.Story.Talk(Other.Pack));
    Add(S,Item::Wood,7);Add(S,Item::Stone,2);assert(Place(S,Piece::Storage));
    assert(Observe(S) && S.Village.ObserveStory(Other.Story,Stations(S)));
    Add(S,Item::Wood,1);assert(Command(S,Action::Deposit,Item::Wood));
    assert(S.Story.GetStage()==Stage::QueueBoards && Other.Story.GetStage()==Stage::DepositWood);
    assert(S.Story.EnterSandbox() && Command(S,Action::Mill));
    assert(S.Story.GetStage()==Stage::QueueBoards && !S.Village.ObserveStory(S.Story,Stations(S)));
    S=Restart(S,3);assert(S.Story.GetMode()==SurvivalStory::Mode::Sandbox);
}
/** Existing residents need not be recruited twice; missing structures cannot satisfy shared facts. */
static void ExistingSettlement() {
    auto S=FinishTwo();auto& Q=S.Story;
    assert(Q.Talk(S.Pack));
    Add(S,Item::Wood,7);Add(S,Item::Stone,2);assert(Place(S,Piece::Storage));
    assert(Observe(S));Add(S,Item::Wood,1);assert(Command(S,Action::Deposit,Item::Wood));
    // A pre-existing resident in the world was paid and trained before this personal lesson.
    Add(S,Item::Wood,3);Add(S,Item::Bark,2);assert(Place(S,Piece::Bed));
    Add(S,Item::Food,4);
    for(int I=0;I<4;++I) assert(Command(S,Action::Deposit,Item::Food));
    assert(Command(S,Action::Recruit));Tick(S,30);assert(S.Village.Workers==1);
    assert(Command(S,Action::Mill) && Q.GetStage()==Stage::PrepareHousing);
    assert(!S.Village.ObserveStory(Q,Sites{}));
    assert(Observe(S) && Q.GetStage()==Stage::RecruitResident);
    assert(Observe(S) && Q.GetStage()==Stage::AssignResident && S.Village.Workers==1);
}
/** Validate stable journal windows, save versions, and corrupted chapter bounds. */
static void Bounds() {
    using namespace SurvivalStory;
    for(int I=0;I<=LastStage;++I) {
        auto Step=static_cast<Stage>(I);
        assert(IsChapterThree(Step)==(I>=14));
        assert(SaveVersion(Step)==(I>=14?3:I>=8?2:1));
        assert(JournalFirst(Step)==(I>=14?14:I>=8?8:0));
        assert(JournalEnd(Step)==(I>=14?25:I>=8?13:7));
        assert(JournalProgress(Step)==I-JournalFirst(Step));
        assert(NeedsTownObservation(Step)==(I==14 || I==17 || I==18 || I==20));
        assert(NeedsMentor(Step)==(I==0 || I==6 || I==7 || I==12 || I==13 || I==24));
        assert(*Title(Step) && *Objective(Step) && *Dialogue(Step));
    }
    assert(StageLimit(1)==7 && StageLimit(2)==13 && StageLimit(3)==25 && StageLimit(4)==-1);
    auto S=FinishTwo();assert(S.Story.Talk(S.Pack));
    auto Bytes=LegacyChapter(S,3);
    constexpr int StepOffset=1+2*SurvivalInventory::Slots+SurvivalEquipment::Slots+2;
    for(int Case=0;Case<4;++Case) {
        auto Bad=Bytes;
        if(Case==0) Bad.Words[0]=2;
        if(Case==1) Bad.Words[StepOffset]=26;
        if(Case==2) Bad.Words[StepOffset+1+HammerRecipe]=0;
        if(Case==3) Bad.Words.pop_back();
        Snapshot Out;assert(!Out.Save(Bad));
    }
}
/** Test the current full chain, shared ownership and checkpoint bounds. */
int main() {Bounds();Campaign();SharedAndSandbox();ExistingSettlement();std::cout<<"Chapter III settlement, time, trade, mining, checkpoint and ownership E2E PASS\n";}
