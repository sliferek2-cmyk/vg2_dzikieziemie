#include "chapter_fixture.h"
#include "../../Source/SurvivalStarter/SurvivalWorldModel.h"
#include <cassert>
#include <iostream>

using SurvivalStory::Stage;
using SurvivalStory::HammerRecipe;
using SurvivalBuild::Piece;
using SurvivalInventory::Item;
using DzWorld::Snapshot;

/** Finds the actual stack to equip. */
static int Find(const Snapshot& S,Item Type) {
    for(int I=0;I<SurvivalInventory::Slots;++I) if(S.Pack.Get(I).Type==Type) return I;
    return -1;
}

/** Creates an authentic finished first chapter using the original transactions. */
static Snapshot FinishFirst() {
    Snapshot S;
    assert(S.Story.Begin() && S.Story.Talk(S.Pack));
    assert(S.Pack.Add(Item::Wood,6)==6 && S.Pack.Add(Item::Bark,6)==6);
    assert(S.Story.ObserveGathering(S.Pack));
    assert(SurvivalEquipment::Craft(S.Pack,0) && S.Story.Crafted(0));
    assert(SurvivalEquipment::Craft(S.Pack,3) && S.Story.Crafted(3));
    assert(S.Gear.Equip(S.Pack,Find(S,Item::Cap)) && S.Story.Equipped(Item::Cap));
    assert(SurvivalBuild::Spend(S.Pack,Piece::Floor) && S.Story.Built(Piece::Floor));
    assert(S.Story.Talk(S.Pack) && S.Story.GetStage()==Stage::Complete);
    return S;
}

/** Serializes and reloads a solo checkpoint, verifying deterministic round trip. */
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

/** Exercises chapter journal boundaries and mentor prompts for every valid milestone. */
static void Journal() {
    using namespace SurvivalStory;
    for(int I=0;I<=ChapterTwoEnd;++I) {
        const auto Step=static_cast<Stage>(I);
        assert(IsChapterTwo(Step)==(I>=8));
        assert(JournalFirst(Step)==(I>=8?8:0));
        assert(JournalEnd(Step)==(I>=8?13:7));
        assert(JournalProgress(Step)==(I>=8?I-8:I));
        assert(NeedsMentor(Step)==(I==0 || I==6 || I==7 || I==12 || I==13));
        assert(*Title(Step) && *Objective(Step) && *Dialogue(Step));
    }
}

/** Full chapter with real cost transactions, failed attempts, and restarts at every stage. */
static void SecondChapter() {
    auto S=Restart(FinishFirst(),1);
    auto& Q=S.Story;
    assert(Q.Talk(S.Pack) && Q.GetStage()==Stage::LearnHammer);
    S=Restart(S,2);
    assert(!Q.AllowsRecipe(HammerRecipe) && !Q.Crafted(HammerRecipe) && !Q.Equipped(Item::StoneHammer));
    assert(!Q.Talk(S.Pack) && !Q.Built(Piece::Workshop));
    assert(Q.LearnRecipe(16) && Q.GetStage()==Stage::LearnHammer);
    const int Weight=S.Pack.Weight()+S.Gear.Weight();
    assert(Q.LearnRecipe(HammerRecipe) && Q.GetStage()==Stage::CraftHammer);
    assert(!Q.LearnRecipe(HammerRecipe) && S.Pack.Weight()+S.Gear.Weight()==Weight);
    S=Restart(S,2);
    assert(Q.AllowsRecipe(HammerRecipe) && !SurvivalEquipment::Craft(S.Pack,HammerRecipe));
    assert(S.Pack.Add(Item::Stone,2)==2 && S.Pack.Add(Item::Branch,1)==1);
    assert(SurvivalEquipment::Craft(S.Pack,0));
    assert(SurvivalEquipment::Craft(S.Pack,HammerRecipe) && Q.Crafted(HammerRecipe));
    assert(!Q.Crafted(HammerRecipe) && !Q.Equipped(Item::Torch));
    S=Restart(S,2);
    assert(!S.Gear.EquipTo(S.Pack,Find(S,Item::StoneHammer),SurvivalEquipment::Slot::Head));
    assert(S.Gear.Equip(S.Pack,Find(S,Item::StoneHammer)) && Q.Equipped(Item::StoneHammer));
    assert(S.Gear.Get(static_cast<int>(SurvivalEquipment::Slot::Utility))==Item::StoneHammer);
    S=Restart(S,2);
    assert(Q.GetStage()==Stage::BuildWorkshop && !Q.Built(Piece::Floor));
    assert(!SurvivalBuild::Spend(S.Pack,Piece::Workshop));
    assert(S.Pack.Add(Item::Wood,5)==5 && S.Pack.Add(Item::Stone,4)==4);
    assert(SurvivalBuild::Spend(S.Pack,Piece::Workshop) && Q.Built(Piece::Workshop));
    assert(!Q.Built(Piece::Workshop));
    S=Restart(S,2);
    const int EndWeight=S.Pack.Weight()+S.Gear.Weight();
    assert(Q.Talk(S.Pack) && Q.GetStage()==Stage::ChapterTwoComplete);
    assert(S.Pack.Weight()+S.Gear.Weight()==EndWeight);
    S=Restart(S,2);
    assert(Q.GetStage()==Stage::ChapterTwoComplete && Q.Knows(SurvivalStory::Skill::AdvancedCraft));
    for(int I=8;I<13;++I) assert(Q.Completed(static_cast<Stage>(I)));
    assert(!Q.Completed(Stage::Complete) && !Q.Completed(Stage::ChapterTwoComplete));
    assert(Q.Talk(S.Pack) && Q.GetStage()==Stage::PrepareStorage);
    assert(!Q.Talk(S.Pack) && S.Pack.Weight()+S.Gear.Weight()==EndWeight);
}

/** Existing players who already studied the hammer cannot get stuck or receive free equipment. */
static void LegacyAndSandbox() {
    auto S=FinishFirst();
    assert(S.Story.LearnRecipe(HammerRecipe));
    S=Restart(S,1);
    assert(S.Story.Talk(S.Pack) && S.Story.GetStage()==Stage::CraftHammer);
    assert(S.Story.EnterSandbox());
    assert(!S.Story.Crafted(HammerRecipe) && !S.Story.Talk(S.Pack));
    S=Restart(S,2);
    assert(S.Story.GetMode()==SurvivalStory::Mode::Sandbox && S.Story.GetStage()==Stage::CraftHammer);
}

/** Corrupt state, downgraded version, and unknown stages cannot be restored. */
static void RejectCorruption() {
    auto S=FinishFirst();
    assert(S.Story.Talk(S.Pack) && S.Story.LearnRecipe(HammerRecipe));
    auto Bytes=LegacyChapter(S,2);
    constexpr int StepOffset=1+2*SurvivalInventory::Slots+SurvivalEquipment::Slots+2;
    constexpr int HammerOffset=StepOffset+1+HammerRecipe;
    assert(Bytes.Words[StepOffset]==9 && Bytes.Words[HammerOffset]==1);
    for(int Case=0;Case<4;++Case) {
        auto Invalid=Bytes;
        if(Case==0) Invalid.Words[0]=1;
        if(Case==1) Invalid.Words[StepOffset]=14;
        if(Case==2) Invalid.Words[HammerOffset]=0;
        if(Case==3) Invalid.Words.pop_back();
        Snapshot Out;assert(!Out.Save(Invalid));
    }
}

/** Runs isolated journal checks plus portable cross-system campaign E2E. */
int main() {
    Journal();SecondChapter();LegacyAndSandbox();RejectCorruption();
    std::cout<<"Chapter II journal, transactions, seven checkpoint reloads, legacy/sandbox and malformed saves PASS\n";
}
