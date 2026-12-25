#include "../../Source/SurvivalStarter/SurvivalWorldModel.h"
#include <cassert>
#include <iostream>
using namespace DzWorld;
/** Verify mixed-cost construction, rollback, and every selectable footprint. */
static void Construction(){
    Model Pack;
    Pack.Add(Item::Wood,7);
    assert(!SurvivalBuild::Spend(Pack,Piece::Storage) && Pack.Count(Item::Wood)==7);
    Pack.Add(Item::Stone,2);
    assert(SurvivalBuild::Spend(Pack,Piece::Storage) && !Pack.Weight());
    assert(SurvivalBuild::Refund(Pack,Piece::Storage) && Pack.Count(Item::Stone)==1);
    auto P=Piece::Floor;
    for(int I=0;I<static_cast<int>(Piece::Count);++I){
        assert(static_cast<int>(P)==I && SurvivalBuild::Definition(P).Amount>0);
        P=SurvivalBuild::Next(P);
    }
    assert(P==Piece::Floor);
}
/** Provide a settlement with each station type. */
static Sites Stations(){
    Sites B;
    for(int I=0;I<static_cast<int>(Piece::Count);++I) B.Add(static_cast<Piece>(I));
    B.Add(Piece::Count);
    assert(B[Piece::Bed]==1);
    return B;
}
/** Exercise capacity, invalid commands and server contention for one resource. */
static void Transfers(){
    Town T; Model A,B; Sites S;
    A.Add(Item::Wood,1);
    assert(!T.Apply(Action::Deposit,3,A,S));
    S.Add(Piece::Storage);
    assert(T.Apply(Action::Deposit,3,A,S) && T.Mass()==1000);
    assert(T.Apply(Action::Withdraw,3,B,S) && !T.Apply(Action::Withdraw,3,A,S));
    assert(!T.Transfer(A,-1,false) && !T.Apply(Action::Count,1,B,S));
    T.Stock[3]=240;assert(!T.Transfer(B,3,true) && B.Count(Item::Wood)==1);
    A.Add(Item::Stone,20);assert(!T.Transfer(A,3,false) && T.Stock[3]==240);
}
/** Verify that drought pauses growth and that rain permits all three harvests. */
static void Farming(){
    for(int Seed:{1,2,3}){
        Town T;T.Stock[1]=1;T.Stock[2]=1;
        const auto B=Stations();
        assert(!T.Farm(Action::Sow,4) && T.Farm(Action::Sow,Seed));
        T.Tick(B,false);assert(T.Age==0);
        assert(T.Farm(Action::Irrigate,0));
        T.Tick(B,false);assert(T.Age==1);
        for(int I=0;I<32;++I) T.Tick(B,true);
        assert(T.Ready() && T.Farm(Action::Harvest,0) && !T.Farm(Action::Harvest,0));
        assert(T.Stock[1]==(Seed==1?7:Seed==2?6:8));
    }
}
/** Save a busy settlement, resume after a restart and trade only finished goods. */
static void RoundTrip(){
    Snapshot A;
    A.Story.Begin();A.Gear.GrantStarterTools();A.Pack.Add(Item::Wood,4);
    A.Player.X=-72;A.Bars[0]=75000;A.Look.Set(SurvivalAvatar::Height,9);
    Record R;R.Node.Strike(SurvivalHarvest::Tool::Axe);A.Objects[2].push_back(R);
    R.Type=static_cast<int>(Piece::Well);A.Objects[0].push_back(R);
    R.Type=4;R.Amount=6;A.Objects[1].push_back(R);
    auto& T=A.Village;auto B=Stations();
    T.Stock[1]=10;T.Stock[3]=2;T.Stock[6]=1;
    assert(T.Produce(Action::Poultry,B) && T.Produce(Action::Mill,B));
    assert(T.Village(Action::Recruit,B) && !T.Village(Action::Recruit,B));
    for(int I=0;I<6;++I) T.Tick(B,false);
    T.Jobs(Sites{});assert(T.MillTime==6);
    Stream S;assert(A.Save(S));
    S.Reading=true;
    Snapshot C;assert(C.Save(S));
    assert(C.Player.X==-72 && C.Bars[0]==75000 && C.Pack.Count(Item::Wood)==4);
    assert(C.Look.Cm()==191 && !C.Gear.GrantStarterTools());
    assert(C.Objects[2][0].Node.GetRemaining()==2 && C.Objects[1][0].Amount==6);
    Stream Again;assert(C.Save(Again) && Again.Words==S.Words);
    auto& U=C.Village;
    for(int I=0;I<24;++I) U.Tick(B,false);
    assert(U.Eggs==1 && U.Workers==1 && U.Boards==2);
    assert(U.Apply(Action::Cook,1,C.Pack,B) && U.Village(Action::Assign,B));
    for(int I=0;I<20;++I) U.Tick(B,false);
    assert(U.Stock[1]==5 && U.Stock[2]==1 && !U.Meals);
    assert(U.Village(Action::Sell,B) && U.Village(Action::Sell,B) && U.Village(Action::Buy,B));
    assert(U.Coins==1 && !U.Village(Action::Buy,B));
    for(size_t I=0;I<S.Words.size();++I){
        Snapshot Bad; auto Cut=S;Cut.Offset=0;Cut.Words.resize(I);assert(!Bad.Save(Cut));
    }
    assert(S.Words.front()==9);
    S.Offset=0;++S.Words[0];Snapshot Bad;assert(!Bad.Save(S));
    std::cout<<"After restore: workers="<<U.Workers<<" food="<<U.Stock[1]<<" water="<<U.Stock[2]<<" coins="<<U.Coins<<"\n";
}
/** Rain delays ignition; saving mid-roast must preserve the paid egg. */
static void Cooking(){
    Town T;T.Stock[3]=1;T.Eggs=1;
    assert(T.Produce(Action::Cook,Stations()));
    T.Sky.Sky=SurvivalFire::Weather::Rain;T.Cook();
    assert(T.Fire.Read().Moisture>15 && T.Fire.Read().Cooked==0 && !T.Stock[3]);
    T.Sky.Sky=SurvivalFire::Weather::Clear;
    for(int I=0;I<48;++I) T.Cook();
    Stream S;T.Save(S);S.Reading=true;Town Copy;Copy.Save(S);
    assert(S.Good && Copy.Fire.Read().HasEgg && Copy.Fire.Read().Cooked>0);
    for(int I=0;I<22;++I) Copy.Cook();
    assert(Copy.Stock[1]==2 && !Copy.Eggs && !Copy.Fire.Read().HasEgg);
}
/** Verify housing loss, additional workers and reduced pen capacity. */
static void CapacityChanges(){
    Town T; Sites B;
    B.Add(Piece::Storage); B.Add(Piece::Well);
    T.Workers=2; T.Role=1;
    for(int I=0;I<20;++I) T.Tick(B,false);
    assert(T.Stock[2]==0);
    B.Add(Piece::Bed); B.Add(Piece::Bed);
    for(int I=0;I<10;++I) T.Tick(B,false);
    assert(T.Stock[2]==1);
    B.Add(Piece::Pen); T.Hens=8; T.Stock[1]=2;
    for(int I=0;I<30;++I) T.Tick(B,false);
    assert(T.Eggs==4 && T.Stock[1]==1);
}
/** Verify fractional work carry and prevent progress transfer between roles. */
static void WorkerThroughput(){
    Town T; Sites B;
    B.Add(Piece::Storage); B.Add(Piece::Well);
    for(int I=0;I<32;++I) B.Add(Piece::Bed);
    T.Workers=32; T.Role=1;
    for(int I=0;I<5;++I) T.Tick(B,false);
    assert(T.Stock[2]==8 && T.WorkTime==0);
    T.Tick(B,false);
    assert(T.Stock[2]==9 && T.WorkTime==12);
    assert(T.Village(Action::Assign,B) && T.Role==2 && T.WorkTime==0);
}
/** Execute portable unit and cross-system tests. */
int main(){WorkerThroughput();CapacityChanges();Cooking();Construction();Transfers();Farming();RoundTrip();std::cout<<"World PASS\n";}
