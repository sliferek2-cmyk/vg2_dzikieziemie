#include "../../Source/SurvivalStarter/SurvivalStoryModel.h"
#include "../../Source/SurvivalStarter/SurvivalHarvestModel.h"
#include <cassert>
#include <cstring>
#include <iostream>

using SurvivalStory::Stage;
using SurvivalStory::Skill;
using SurvivalInventory::Item;

/** Finds the actual stack used by a successful equipment transaction. */
static int Find(const SurvivalInventory::Model& Pack,Item Type)
{
    for(int I=0;I<SurvivalInventory::Slots;++I) if(Pack.Get(I).Type==Type) return I;
    return -1;
}

/** Exercises every recipe requirement and every milestone's nonempty UI copy. */
static void TestCatalog()
{
    for(int I=0;I<=SurvivalStory::LastStage;++I) {
        const auto Step=static_cast<Stage>(I);
        assert(std::strlen(SurvivalStory::Title(Step))>0);
        assert(std::strlen(SurvivalStory::Objective(Step))>0);
        assert(std::strlen(SurvivalStory::Dialogue(Step))>0);
    }
    for(int I=0;I<static_cast<int>(Skill::Count);++I) assert(std::strlen(SurvivalStory::SkillName(static_cast<Skill>(I)))>0);
    for(int I=0;I<SurvivalEquipment::Recipes;++I) assert(SurvivalStory::RequiredForRecipe(I)!=Skill::Count);
    assert(SurvivalStory::RequiredForRecipe(-1)==Skill::Count);
    assert(SurvivalStory::RequiredForRecipe(SurvivalEquipment::Recipes)==Skill::Count);
}

/** Completes a full legal tree lifecycle and transfers real harvested resources. */
static void HarvestTree(SurvivalInventory::Model& Pack)
{
    using namespace SurvivalHarvest;
    Node Tree;
    assert(Tree.Strike(Tool::Pickaxe)==Result::WrongTool);
    for(int I=0;I<Hits;++I) Tree.Strike(Tool::Axe);
    Tree.Advance(SettleSeconds);
    for(int I=0;I<Cuts;++I) Tree.Strike(Tool::Axe);
    assert(Tree.Collect(Pack)==Result::Collected);
    assert(Tree.Collect(Pack)==Result::Empty);
}

/** E2E from meeting the mentor through real harvest/craft/equip/build to one-time completion. */
static void TestChapter()
{
    SurvivalStory::Model Story; SurvivalInventory::Model Pack; SurvivalEquipment::Outfit Gear;
    assert(Story.GetMode()==SurvivalStory::Mode::Uninitialized && Story.AllowsRecipe(0));
    assert(Story.Begin() && !Story.Begin());
    assert(Story.GetStage()==Stage::MeetMentor && !Story.AllowsRecipe(0) && !Story.AllowsBuild());
    assert(!Story.Knows(Skill::Gathering) && !Story.Completed(Stage::MeetMentor));
    assert(!Story.Crafted(0) && !Story.Built(SurvivalBuild::Piece::Floor) && !Story.Equipped(Item::Cap));
    assert(Story.Talk(Pack) && Story.GetStage()==Stage::Gather && Story.Knows(Skill::Gathering));
    assert(Story.Completed(Stage::MeetMentor) && !Story.Talk(Pack));
    HarvestTree(Pack);
    assert(Pack.Count(Item::Wood)==3 && Pack.Count(Item::Bark)==3);
    assert(!Story.ObserveGathering(Pack));
    // Dropping and picking up the same materials cannot increase the held count.
    assert(Pack.RemoveType(Item::Bark,3));
    assert(Pack.Add(Item::Bark,3)==3 && !Story.ObserveGathering(Pack));
    HarvestTree(Pack);
    assert(Story.ObserveGathering(Pack) && Story.GetStage()==Stage::CraftRope);
    assert(!Story.ObserveGathering(Pack) && Story.Knows(Skill::FiberCraft));
    assert(Story.AllowsRecipe(0) && !Story.AllowsRecipe(1) && Story.CanLearnRecipe(1) && !Story.AllowsRecipe(3));
    assert(SurvivalEquipment::Craft(Pack,0) && Story.Crafted(0));
    assert(!Story.Crafted(0) && Story.GetStage()==Stage::CraftCap);
    assert(Story.Knows(Skill::Tailoring) && Story.AllowsRecipe(3));
    assert(!Story.AllowsRecipe(14) && !Story.LearnRecipe(14) && !Story.AllowsBuild());
    assert(SurvivalEquipment::Craft(Pack,3) && Story.Crafted(3));
    assert(Story.GetStage()==Stage::EquipCap && !Story.Equipped(Item::Tunic));
    assert(Gear.Equip(Pack,Find(Pack,Item::Cap)) && Story.Equipped(Item::Cap));
    assert(Story.AllowsBuild() && Story.GetStage()==Stage::BuildFloor);
    assert(!Story.Equipped(Item::Cap) && !Story.Built(SurvivalBuild::Piece::Wall));
    assert(SurvivalBuild::Spend(Pack,SurvivalBuild::Piece::Floor));
    assert(Story.Built(SurvivalBuild::Piece::Floor) && Story.GetStage()==Stage::Report);
    assert(!Story.Built(SurvivalBuild::Piece::Floor));
    const auto Before=Pack.Weight()+Gear.Weight();
    assert(Story.Talk(Pack) && Story.GetStage()==Stage::Complete);
    assert(Story.Talk(Pack) && Story.GetStage()==Stage::LearnHammer && Pack.Weight()+Gear.Weight()==Before);
    assert(!Story.Talk(Pack));
    for(int I=0;I<SurvivalStory::Objectives;++I) assert(Story.Completed(static_cast<Stage>(I)));
    assert(!Story.Completed(Stage::Complete));
    for(int I=0;I<SurvivalEquipment::Recipes;++I) {
        assert(Story.CanLearnRecipe(I));
        if(I==0 || I==3) assert(Story.AllowsRecipe(I) && !Story.LearnRecipe(I));
        else {assert(!Story.AllowsRecipe(I) && Story.LearnRecipe(I) && Story.AllowsRecipe(I) && !Story.LearnRecipe(I));}
        assert(Pack.Weight()+Gear.Weight()==Before);
    }
    assert(!Story.LearnRecipe(-1) && !Story.LearnRecipe(99));
    assert(!Story.AllowsRecipe(-1) && !Story.Knows(Skill::Count));
}

/** Pre-collected material counts safely, and free-test mode cannot resume story in-session. */
static void TestSandboxAndPrecollection()
{
    SurvivalStory::Model Story; SurvivalInventory::Model Pack;
    Pack.Add(Item::Wood,6);Pack.Add(Item::Bark,6);
    assert(Story.Begin() && Story.Talk(Pack) && Story.GetStage()==Stage::CraftRope);
    assert(Story.EnterSandbox() && !Story.EnterSandbox() && !Story.Begin());
    assert(Story.GetMode()==SurvivalStory::Mode::Sandbox);
    assert(Story.AllowsBuild() && Story.AllowsRecipe(16) && !Story.AllowsRecipe(99));
    assert(!Story.Crafted(0) && !Story.Equipped(Item::Cap) && !Story.Talk(Pack));
    assert(Story.GetStage()==Stage::CraftRope);
    SurvivalStory::Model Fresh;
    assert(Fresh.EnterSandbox() && !Fresh.Begin());
    assert(Fresh.GetStage()==Stage::MeetMentor);
}

/** Failed inventory transactions do not send progress events and cannot bypass stage requirements. */
static void TestFailedTransactions()
{
    SurvivalStory::Model Story; SurvivalInventory::Model Pack; Story.Begin(); Story.Talk(Pack);
    Pack.Add(Item::Wood,6);Pack.Add(Item::Bark,6);Story.ObserveGathering(Pack);
    assert(Pack.RemoveType(Item::Bark,6));
    assert(!SurvivalEquipment::Craft(Pack,0));
    assert(Story.GetStage()==Stage::CraftRope);
    assert(!Story.Crafted(3) && !Story.Built(SurvivalBuild::Piece::Floor));
    assert(!Story.Completed(Stage::CraftRope));
}

/** Run the portable narrative tests. */
int main()
{
    TestCatalog(); TestChapter(); TestSandboxAndPrecollection(); TestFailedTransactions();
    std::cout<<"Quest progression, skill gates, harvest/craft/equip/build E2E and sandbox: PASS\n";
}

