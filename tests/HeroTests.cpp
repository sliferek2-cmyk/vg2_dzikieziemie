#include "SurvivalWorldModel.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace DzHero;

/** Start a real mentor lesson with enough wood and bark to unlock crafting. */
static DzWorld::Snapshot Lesson(){
    DzWorld::Snapshot S;
    assert(S.Story.Begin());
    assert(!Discovered(Wood,S.Story));
    assert(S.Hero.Earn(Battle,1,S.Story)==0);
    S.Pack.Add(SurvivalInventory::Item::Wood,6);
    S.Pack.Add(SurvivalInventory::Item::Bark,6);
    assert(S.Story.Talk(S.Pack));
    assert(Discovered(Craft,S.Story));
    return S;
}

/** Check reward boundaries, specialisation and costs across every possible rank. */
static void Rules(){
    auto S=Lesson();
    auto& P=S.Hero;
    assert(P.Valid() && P.Total()==0 && P.Level()==1 && P.Free()==1);
    assert(P.Stamina(true)==-14.f && P.Stamina(false)==9.f && P.Period(Ore)==1.f);
    for(int I:{-1,4,100}){
        assert(!Discovered(I,S.Story) && !P.Train(I) && !P.Eligible(I));
        assert(!P.Earn(I,2,S.Story) && !P.Rank(I) && !P.Bonus(I));
    }
    for(int I=0;I<4;++I){
        assert(!P.Earn(I,0,S.Story) && !P.Earn(I,-2,S.Story));
        for(int X=0;X<=150;++X){
            Progress Trial;
            Trial.Practice[I]=X;
            assert(Trial.Rank(I)==(X>=10)+(X>=30)+(X>=60)+(X>=100)+(X>=150));
            assert(Trial.Level()==1);
        }
    }
    float Cm=0;
    assert(!P.Travel(Cm,0,S.Story) && !P.Travel(Cm,1001,S.Story));
    for(int I=1;I<=10;I++)assert(P.Travel(Cm,1000,S.Story)==(I==10));
    assert(P.Total()==1 && P.Earn(Battle,1,S.Story)==10 && P.Free()==2);
    assert(P.Train(Battle) && P.Bonus(Battle)==6);
    assert(P.Earn(Craft,30,S.Story)==60 && P.Level()==2);
    for(int I=0;I<3;++I)assert(P.Train(Craft));
    assert(!P.Train(Craft) && P.Free()==1 && P.Stamina(true)>-14);
    for(int I=0;I<3;++I)P.Earn(I,2147483647,S.Story);
    assert(P.Gather()==155 && P.Level()==2);
    assert(!P.Explore(0,0,S.Story));
    for(int L=3;L<=50;++L){
        P.Advance(10);
        assert(P.Level()==L && P.Passive()==2*(L/10) && P.Free()==L-1);
    }
    assert(P.Advance(2147483647)==0);
    for(int I=0;I<4;++I){
        for(int J=0;J<5;++J)assert(P.Explore(I,J,S.Story) && P.Valid());
        assert(!P.Explore(I,5,S.Story));
        while(P.Train(I)){}
        assert(P.Talents[I]==(I==Ore?0:5));
    }
    assert(P.Passive()==0 && P.Speed()>1.14f && P.Period(Wood)>1.8f && P.Stamina(false)>12);
    assert(S.Story.EnterSandbox());
    Progress Fresh;
    assert(!Fresh.Earn(Ore,1,S.Story));
}

/** Read the full game checkpoint using a fresh stream. */
static bool Restore(const DzWorld::Stream& Source,DzWorld::Snapshot& Target){
    auto In=Source;
    In.Reading=true;
    return Target.Save(In);
}

/** Ensure malformed or overspent saves cannot reach the live player. */
static void Corruption(){
    auto S=Lesson();
    DzWorld::Stream Data;
    assert(S.Save(Data));
    const auto N=Data.Words.size()-69;
    for(int I=1;I<=8;++I){
        auto Bad=Data;
        Bad.Words[N-I]=I>4?151:6;
        assert(!Restore(Bad,S));
        Bad.Words[N-I]=-1;
        assert(!Restore(Bad,S));
    }
    auto Bad=Data;
    Bad.Words[N-2]=1;
    assert(!Restore(Bad,S));
    Bad.Words[N-5]=60;
    Bad.Words[N-2]=2;
    assert(!Restore(Bad,S));
    Bad=Data;
    Bad.Words.push_back(0);
    assert(!Restore(Bad,S));
    Data.Words.pop_back();
    assert(!Restore(Data,S));
}

/** Model E2E: earn lessons, harvest two trees, craft, train and reload. */
static void Campaign(){
    DzWorld::Snapshot S;
    assert(S.Story.Begin() && S.Story.Talk(S.Pack));
    assert(!Discovered(Craft,S.Story));
    using namespace SurvivalHarvest;
    for(int Tree=0;Tree<2;++Tree){
        Node TreeNode;
        assert(TreeNode.Strike(Tool::Pickaxe)==Result::WrongTool);
        for(int I=0;I<Hits;++I) TreeNode.Strike(Tool::Axe);
        TreeNode.Advance(2.);
        for(int I=0;I<Cuts;++I) TreeNode.Strike(Tool::Axe);
        const int Bundle=TreeNode.GetLoot();
        assert(TreeNode.Collect(S.Pack)==Result::Collected);
        assert(S.Hero.Earn(Wood,Bundle,S.Story)==6);
        S.Story.ObserveGathering(S.Pack);
        assert(TreeNode.Collect(S.Pack)!=Result::Collected);
    }
    assert(S.Story.AllowsRecipe(0) && S.Hero.Level()==1);
    assert(S.Hero.Train(Wood) && S.Hero.Free()==1);
    const int Made=SurvivalEquipment::CraftBatch(S.Pack,0,5);
    assert(Made==3 && S.Hero.Earn(Craft,Made,S.Story)==6);
    S.Story.Crafted(0);
    DzWorld::Stream Data;
    assert(S.Save(Data));
    DzWorld::Snapshot Copy;
    assert(Restore(Data,Copy));
    assert(Copy.Hero.Total()==0 && Copy.Hero.Bonus(Wood)==6 && Copy.Hero.Free()==1);
    assert(Copy.Story.GetStage()==S.Story.GetStage());
    DzWorld::Stream Again;
    assert(Copy.Save(Again) && Again.Words==Data.Words);
    Data.Words.resize(Data.Words.size()-60);
    Data.Words[0]=8;
    assert(Restore(Data,Copy) && Copy.Hero.Mastery(0,0)==1 && Copy.Hero.Bonus(Wood)==6);
    Data.Words.resize(Data.Words.size()-5);
    Data.Words[0]=7;
    assert(Restore(Data,Copy) && Copy.Hero.Level()==2 && Copy.Hero.Talents[0]==1);
    Data.Words.resize(Data.Words.size()-4);
    Data.Words[0]=6;
    Copy.Hero.Attributes[0]=1;
    assert(Restore(Data,Copy) && Copy.Hero.Bonus(Wood)==6 && Copy.Hero.AttributePoints()==2);
    assert(Copy.Hero.Total()==10 && Copy.Hero.Attributes[0]==0);
    Data.Words.resize(Data.Words.size()-8);
    Data.Words[0]=5;
    assert(Restore(Data,Copy) && Copy.Hero.Total()==0 && Copy.Hero.Free()==1);
    assert(Copy.Story.GetStage()==S.Story.GetStage());
}

/** Validate every mastery threshold, failed allocations and v7 round-trip. */
static void Attributes(){
    auto S=Lesson();
    auto& P=S.Hero;
    SurvivalStory::Model NewStory;
    assert(!P.Invest(Strength,NewStory) && !P.Invest(-1,S.Story) && !P.Invest(4,S.Story));
    assert(P.AttributePoints()==1 && P.Required(Strength)==1);
    assert(P.Invest(Strength,S.Story) && !P.Invest(Dexterity,S.Story));
    assert(P.RewardFor(-1,1)==0 && P.RewardFor(Ore,0)==0);
    P.Practice[Wood]=10;
    assert(!P.Invest(Strength,S.Story));
    P.Advance(10);
    assert(P.Invest(Strength,S.Story) && !P.Invest(Strength,S.Story));
    for(int I=0;I<4;++I){
        P=Progress{};
        P.Advance(40);
        for(int Tier=1;Tier<=5;++Tier){
            assert(P.Invest(I,S.Story));
            assert(P.Valid() && P.AttributePoints()==5-Tier && P.Free()==5-Tier);
        }
        assert(!P.Invest(I,S.Story) && !P.Required(I));
        assert(std::abs(P.StrikePower(100,false,35,70)-(I==Strength?128.f:100.f))<.001f);
        assert(std::abs(P.StrikePower(100,true,35,70)-(I==Dexterity?128.f:100.f))<.001f);
        assert(std::abs(P.StrikePower(100,false,36,70)-(I==Strength?120.f:100.f))<.001f);
        assert(std::abs(P.StrikePower(100,true,35,69)-(I==Dexterity?120.f:100.f))<.001f);
        assert(P.Starvation()==(I==Endurance?1.5f:2.f));
        assert(std::abs(P.Stamina(true)-(I==Endurance?-11.2f:-14.f))<.001f);
        assert(P.Earn(Craft,2,S.Story)==(I==Intellect?14:4));
        assert(P.Earn(Ore,1,S.Story)==(I==Intellect?7:5));
        DzWorld::Stream Data;
        assert(S.Save(Data));
        DzWorld::Snapshot Copy;
        assert(Restore(Data,Copy) && Copy.Hero.Attributes[I]==5);
        Data.Words.back()=4;
        assert(!Restore(Data,Copy));
    }
    P=Progress{};
    P.Attributes[0]=2;
    assert(!P.Valid());
    P.Attributes[0]=1;P.Attributes[1]=1;
    assert(!P.Valid());
    std::cout<<"PASS: four attribute branches, combat, survival, rewards and v6/v7 saves\n";
}

/** All sixty skills must have independent thresholds and survive a save round-trip. */
static void MasteryLevels(){
    auto S=Lesson(); auto& P=S.Hero;
    P.Advance(490);
    for(int I=0;I<4;++I){
        P.Practice[I]=150;
        for(int J=0;J<5;++J){
            assert(P.Train(I) && P.Invest(I,S.Story) && P.Explore(I,J,S.Story));
        }
    }
    for(int B=0;B<12;++B){
        assert(P.Learned(B)==5 && !P.Growth(B));
        for(int X=0;X<=110;++X){
            const int Extra=(X>=10)+(X>=30)+(X>=60)+(X>=100);
            for(int J=0;J<5;++J)assert(P.Mastery(B,J)==1+Extra);
            assert(P.Growth(B)==5*Extra);
            P.StudyBranch(B,1);
        }
    }
    assert(P.Valid() && P.Bonus(Wood)==50 && P.Stamina(true)<0 && P.Period(Ore)>6);
    assert(P.RewardFor(Craft,1)==27 && P.RewardFor(Wood,1)==27);
    assert(P.StrikePower(100,true,100,0)>139 && P.Speed()>1.34f);
    DzWorld::Stream Data;DzWorld::Snapshot Copy;
    assert(S.Save(Data) && Restore(Data,Copy) && Copy.Hero.Growth(11)==20);
    Data.Words.back()=101;assert(!Restore(Data,Copy));
    auto T=Lesson();auto& A=T.Hero;
    A.Earn(Wood,15,T.Story);assert(A.Train(Wood));
    A.Earn(Wood,5,T.Story);assert(A.Train(Wood));
    assert(A.Mastery(0,0)==2 && A.Mastery(0,1)==1 && !A.Mastery(0,2));
    A.Study[0][3]=10;assert(!A.Valid());
}

/** Run unit and integration suites under assertions. */
int main(){
    MasteryLevels(); Rules(); Corruption(); Campaign(); Attributes();
    std::cout<<"PASS: progression, corrupted saves, campaign and v5 migration\n";
}
