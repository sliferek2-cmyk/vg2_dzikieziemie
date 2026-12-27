#include "SurvivalWorldModel.h"
#include "MiraRoad.h"
#include "SurvivalNight.h"
#include "SurvivalEcology.h"
#include <cassert>
// Remove regional colours and cut before reconstructing v45 checkpoints.
static void StripRegional(DzWorld::Stream& Data){
    FMiraState Legacy;
    DzWorld::Stream Header;Legacy.Save(Header,45);
    const auto First=Data.Words.begin()+Header.Words.size()+3+2*SurvivalInventory::Slots+SurvivalEquipment::Slots;
    Data.Words.erase(First+4+SurvivalEquipment::Recipes+SurvivalAvatar::Count);
    Data.Words.erase(First,First+2);
}
// Recreate the v41 equipment layout before stripping older campaign blocks.
static void StripHarness(DzWorld::Stream& Data){
    FMiraState Legacy;
    DzWorld::Stream Header;Legacy.Save(Header,41);
    const auto First=Data.Words.begin()+Header.Words.size()+2+2*SurvivalInventory::Slots+
        SurvivalEquipment::Slots+3+SurvivalEquipment::HarnessRecipe;
    Data.Words.erase(First,First+SurvivalEquipment::Recipes-SurvivalEquipment::HarnessRecipe);
}
int main(){
    DzWorld::Snapshot A;
    A.Story.Begin();A.WithMira=true;
    A.Mira.Made[1]=7;
    A.Hero.Advance(310);
    for(int K=0;K<10;K++){
        A.Mira.Ash[K].Step=K%6;A.Mira.Ash[K].Floor=K+1;A.Mira.Ash[K].Shelter=K%2;
        A.Mira.Debt[K].Step=K%7;A.Mira.Debt[K].Floor=K+1;
        A.Mira.Oath[K]=K%7;A.Mira.Seconds[K]=K+1;A.Mira.Threshold[K]=K+5;A.Mira.Trace[K]=K%9;A.Mira.Demand[K]=K%3+1;A.Mira.Contract[K]=1;
        A.Mira.Required[K]=3;
        A.Mira.Trophies[K]=2;
        A.Mira.MinEnemy[K]=DzHabitat::Low(K);
        for(int N=0;N<8;N++)assert(A.Goods.gather(K,N,15));
        for(int R:{0,51,78})assert(A.Goods.hunt(K,R)>=0);
    }
    DzWorld::Stream Data;assert(A.Save(Data)&&Data.Words[0]==46);
    Data.Reading=true;
    DzWorld::Snapshot B;assert(B.Save(Data));
    assert(B.Hero.Level()==32&&B.Mira.Made[1]==7);
    for(int K=0;K<10;K++){
        assert(B.Mira.Ash[K].Step==K%6&&B.Mira.Ash[K].Floor==K+1&&B.Mira.Ash[K].Shelter==K%2);
        assert(B.Mira.Debt[K].Step==K%7&&B.Mira.Debt[K].Floor==K+1);
        assert(B.Mira.Oath[K]==K%7&&B.Mira.Seconds[K]==K+1&&B.Mira.Threshold[K]==K+5);
        assert(B.Mira.Trace[K]==K%9&&B.Mira.Demand[K]==K%3+1);
        assert(B.Mira.MinEnemy[K]==DzHabitat::Low(K)&&B.Mira.Trophies[K]==2);
        for(int I=0;I<6;I++)assert(B.Goods.stock[K][I]>0);
        for(int N=0;N<8;N++)assert(B.Goods.wait[K][N]==120);
    }
    FMiraState Cases;
    assert(!Cases.AshEnding(0)&&!Cases.AshEnding(1));
    Cases.Ash[4].Step=1;Cases.Ash[4].Floor=10;
    Cases.AshKill(4,9);assert(!Cases.Ash[4].Kill);
    Cases.AshKill(4,10);assert(Cases.Ash[4].Kill);
    Cases.Ash[4].Step=3;Cases.Ash[4].Shelter=1;
    assert(Cases.AshPrice(5,4)==2);
    Cases.Ash[4].Step=4;assert(Cases.AshPrice(5,4)==1);
    Cases.Oath[5]=5;assert(Cases.AshPrice(5,4)==0);
    for(int Public=0;Public<=10;++Public)for(int Safe=0;Safe<=10;++Safe){
        FMiraState Book;
        for(int K=0;K<10;++K){
            Book.Ash[K].Step=K<Public?4:5;
            Book.Ash[K].Shelter=K<Safe;
        }
        assert(Book.AshSafe()==Safe&&Book.AshPublic()==Public&&Book.AshCount()==30);
        assert(Book.AshEnding(0)==(Public>=6?1:5)+(Safe<5));
        assert(Book.AshEnding(1)==3+(Safe<5));
        Book.Verdict=Book.AshEnding(0);
        assert(Book.AshCount()==31&&!Book.AshEnding(0)&&!Book.AshEnding(1));
    }
    DzWorld::Snapshot FinalSave;
    FinalSave.Story.Begin();FinalSave.WithMira=true;
    for(auto& Case:FinalSave.Mira.Ash){Case.Step=4;Case.Shelter=1;}
    FinalSave.Mira.Verdict=FinalSave.Mira.AshEnding(0);
    DzWorld::Stream Archive;assert(FinalSave.Save(Archive));Archive.Reading=true;
    DzWorld::Snapshot Restored;assert(Restored.Save(Archive));
    assert(Restored.Mira.Verdict==1&&Restored.Mira.AshCount()==31&&!Restored.Mira.AshEnding(1));
    for(int Verdict=1;Verdict<=6;++Verdict)for(int Saved=0;Saved<=10;++Saved){
        FMiraState Fate;
        Fate.Verdict=Verdict;
        assert(!Fate.HeroEnding(0)&&!Fate.HeroEnding(1));
        for(int K=0;K<10;++K)Fate.After[K].Step=K<Saved?5:6;
        assert(Fate.AfterCount()==30&&Fate.Havens()==Saved&&Fate.Bounty()==10-Saved);
        assert(Fate.FoodPrice()==5-(Saved+2)/3);
        assert(Fate.HeroEnding(0)==(Saved>=6?1:2));
        assert(Fate.HeroEnding(1)==(Saved>=6?3:4));
        for(int Office=0;Office<2;++Office){
            auto Result=Fate;
            Result.LegacyEnd=Result.HeroEnding(Office);
            assert(!Result.HeroEnding(0)&&!Result.HeroEnding(1)&&Result.AfterCount()==31);
            assert(Result.Bounty()==(Office?15-Saved:0));
            assert(Result.FoodPrice()==(Office?5:Saved>=6?1:Fate.FoodPrice()));
        }
    }
    FMiraState Chase;Chase.Ash[4].Step=4;Chase.After[4].Step=3;Chase.After[4].Floor=12;
    Chase.AfterKill(4,11);Chase.AfterKill(3,60);assert(!Chase.After[4].Kills);
    for(int I=0;I<3;++I)Chase.AfterKill(4,12);
    assert(Chase.After[4].Kills==2);
    Chase.Ash[4].Step=5;Chase.After[4].Kills=0;Chase.AfterKill(4,60);assert(!Chase.After[4].Kills);
    for(auto& D:FinalSave.Mira.After)D.Step=5;
    FinalSave.Mira.LegacyEnd=FinalSave.Mira.HeroEnding(0);
    for(int K=0;K<10;++K){
        FinalSave.Mira.RoadMs[K]=K*1000;
        for(int Step:{5,6}){
            assert(MiraRoad::Advance(Step,0,100,false)==0);
            assert(MiraRoad::Advance(Step,0,100,true)==100);
            assert(MiraRoad::Advance(Step,100,100,false)==200);
            assert(MiraRoad::Advance(Step,16800,500,true)==16800);
            for(int I=0;I<3;++I){
                const auto Start=MiraRoad::Walker(K,Step,0,I);
                const auto End=MiraRoad::Walker(K,Step,16800,I);
                assert(std::abs(std::hypot(End.X-Start.X,End.Y-Start.Y)-1560)<.01);
                for(int Ms=0;Ms<=16800;Ms+=100){
                    const auto P=MiraRoad::Walker(K,Step,Ms,I);
                    assert(DzHabitat::At(P.X,P.Y)==K&&MiraRoad::Reserved(P.X,P.Y));
                }
            }
        }
    }
    DzWorld::Stream Later;assert(FinalSave.Save(Later));Later.Reading=true;
    assert(Restored.Save(Later)&&Restored.Mira.LegacyEnd==1&&Restored.Mira.AfterCount()==31);
    for(int K=0;K<10;++K)assert(Restored.Mira.RoadMs[K]==K*1000);
    for(int K=0;K<10;++K){
        auto& J=FinalSave.Mira.Convoy[K];
        J.Begin(5,K==0?MiraRoad::EndMs:8000);
        assert(J.Stage==(K==0?2:1)&&!J.Claim());
        J.Credit(K%2==0);J.Put(0,{-83.7,-212.4});
    }
    DzWorld::Stream Moving;assert(FinalSave.Save(Moving));Moving.Reading=true;
    assert(Restored.Save(Moving));
    for(int K=0;K<10;++K){
        auto& J=Restored.Mira.Convoy[K];
        assert(J.X[0]==-837&&J.Y[0]==-2124&&J.Score==(K%2?1:2));
        J.Stage=3;assert(J.Claim()==1);
        if(K%2){assert(!J.Claim());J.Credit(false);}
        assert(J.Claim()==2&&!J.Claim());
    }
    assert(Restored.Mira.GuardCount()==20);
    assert(MiraRoad::Journey::Reaction(429,true)==3);
    assert(MiraRoad::Journey::Reaction(430,false)==2);
    assert(MiraRoad::Journey::Reaction(850,true)==1);
    assert(MiraRoad::Journey::Reaction(850,false)==0);
    MiraRoad::Journey Pending;
    Pending.Credit(true);assert(Pending.Score==0);
    Pending.Begin(6,0);Pending.Credit(true);assert(!Pending.Claim()&&Pending.Score==2);
    Pending.Stage=3;assert(Pending.Claim()==1&&Pending.Claim()==2&&!Pending.Claim());
    const MiraRoad::XY From{0,0},To{500,0};
    const auto Bypass=MiraRoad::Detour(From,To,[](auto P,auto Q){
        return MiraRoad::SegmentGap(P,Q,{200,0})>80;
    });
    assert(MiraRoad::Gap(Bypass,From)>0&&MiraRoad::Gap(Bypass,To)>0);
    const auto Stop=MiraRoad::Detour(From,To,[](auto,auto){return false;});
    assert(MiraRoad::Gap(Stop,From)==0);
    for(int K=0;K<10;++K){
        auto& Family=FinalSave.Mira.Convoy[K];
        Family.Raid=1;
        Family.Risk(3999,1);assert(Family.Urgent()<0);
        Family.Risk(1,1);assert(Family.Urgent()==1);
        int Plants=0;
        assert(Family.Treat(Plants)&&!Family.Dressing&&!Family.Treat(Plants));
        Family.Risk(12000,0);assert(!Family.Treat(Plants));
        Plants=1;assert(Family.Treat(Plants)&&Plants==0);
        Family.Risk(12000,1);Family.Risk(12000,2);
        Family.Risk(33000,-1);
        assert(Family.Lost()==1&&Family.Leader()==2&&Family.Bleed[2]==12000);
    }
    DzWorld::Stream Hurt;assert(FinalSave.Save(Hurt));Hurt.Reading=true;
    assert(Restored.Save(Hurt));
    for(auto& Family:Restored.Mira.Convoy){
        assert(Family.Raid&&!Family.Dressing&&Family.Lost()==1&&Family.Bleed[2]==12000);
        Family.Risk(12000,0);Family.Risk(45000,-1);
        assert(!Family.Moving()&&Family.Lost()==3&&!Family.Claim());
    }
    assert(Restored.Mira.Havens()==0&&Restored.Mira.Bounty()==0);
    FMiraState Aid;
    int Stock[]={2,1};
    assert(!Aid.Produce(Stock,true)&&Stock[0]==2&&Stock[1]==1);
    assert(Aid.Produce(Stock,false)&&Stock[0]==0&&Aid.Bandages==1);
    Stock[0]=1;Stock[1]=2;
    assert(Aid.Produce(Stock,true)&&Stock[0]==0&&Stock[1]==0);
    for(int K=0;K<10;++K){
        auto& J=Aid.Convoy[K];
        J.Begin(5,0);assert(!J.Swear()&&!J.Lift());
        J.Avenge();assert(!J.Slain);
        J.Bleed[0]=1000;J.Bleed[1]=2000;
        assert(J.Lift()&&J.Carried==0&&!J.Lift());
        J.Dressing=0;
        if(!K){
            assert(Aid.Heal(K,Stock[0],true)&&J.Bleed[1]==45000&&!Aid.Potions&&J.Carried<0);
            assert(Aid.Heal(K,Stock[0],false)&&!Aid.Bandages&&J.Urgent()<0);
        }else{
            J.Risk(1000,-1);assert(J.Carried<0&&J.Lost()==1);
        }
        const int Deaths=1+K%3;
        for(int I=0;I<Deaths;++I)J.Bleed[I]=-1;
        assert(J.Swear()&&!J.Swear()&&J.Quota==Deaths);
        for(int I=0;I<Deaths;++I){assert(!J.FinishVow());J.Avenge();}
        assert(J.FinishVow()&&!J.FinishVow());
    }
    assert(Aid.VowsDone()==10);
    FinalSave.Mira=Aid;FinalSave.Mira.Bandages=3;FinalSave.Mira.Potions=7;
    auto& Lifted=FinalSave.Mira.Convoy[0];
    Lifted.Bleed[1]=9000;assert(Lifted.Lift());
    DzWorld::Stream Carried;assert(FinalSave.Save(Carried));Carried.Reading=true;
    assert(Restored.Save(Carried)&&Restored.Mira.Convoy[0].Carried<0);
    assert(Restored.Mira.Convoy[0].Bleed[1]==9000&&Restored.Mira.VowsDone()==10);
    assert(Restored.Mira.Bandages==3&&Restored.Mira.Potions==7);
    auto& Town=FinalSave.Mira;
    Town.Made[3]=2;Town.Bandages=1;
    assert(!Town.MakeStretcher()&&Town.Made[3]==2);
    Town.Bandages=2;assert(Town.MakeStretcher()&&!Town.MakeStretcher());
    for(int K=0;K<10;++K){
        auto& J=Town.Convoy[K];
        J=MiraRoad::Journey{};J.Begin(5,0);
        int Goods[]={2,2};
        assert(!Town.Rebuild(K,Goods));
        J.Bleed[0]=10000;J.Bleed[1]=10000;J.Bleed[2]=-1;
        assert(!Town.Rebuild(K,Goods)&&J.Lift());
        J.Risk(501,-1,true);J.Risk(499,-1,true);
        assert(J.Bleed[0]==9500&&J.Bleed[1]==9000);
        J.Put(0,MiraRoad::Infirmary);J.Put(1,{0,0});
        assert(J.Attend(1)<0);
        Town.Made[3]=3;Town.Made[7]=2;Town.Bandages=1;
        assert(!Town.BuildClinic(K)&&Town.Made[3]==3);
        Town.Bandages=2;assert(Town.BuildClinic(K)&&!Town.BuildClinic(K));
        assert(Town.Convoy[K].Pharmacy.Doses==2);
        assert(J.Attend(1)==0&&J.Carried<0&&J.Bleed[2]==-1);
        assert(J.Attend(3999)<0&&J.Attend(1)<0);
        J.Put(1,MiraRoad::Infirmary);assert(J.Attend(1)==1);
        J.Stage=3;
        for(int I=0;I<K%3;++I)J.Bleed[I]=-1;
        assert(Town.Rebuild(K,Goods)&&Town.Rebuild(K,Goods)&&Goods[K%2]==0);
        assert(!Town.Rebuild(K,Goods));
        Town.Made[3]=J.Lost();Town.Made[7]=1;
        assert(Town.Rebuild(K,Goods)&&!Town.Rebuild(K,Goods)&&J.Lost()==1+K%3);
    }
    using WatchModel=MiraRoad::Outpost;
    assert(WatchModel::Date(1,40,23)==WatchModel::Date(2,1,1));
    assert(WatchModel::Date(2,1,19)!=WatchModel::Date(2,1,5));
    for(auto& Family:Town.Convoy){
        assert(Family.Inhabited());
        auto& Watch=Family.Post;
        int Wood=1,Rock=5;
        assert(!Watch.Build(Wood,Rock)&&Wood==1&&Rock==5);
        assert(Watch.Start(1)&&!Watch.Kill());
        Watch.Warning=0;assert(Watch.Kill()&&!Watch.Kill()&&!Watch.Claim());
        Watch.Dawn();assert(!Watch.Active()&&!Watch.Start(1));
        assert(Watch.Start(2));Watch.Warning=0;
        assert(!Watch.Hit(29999)&&Watch.Hit(1)&&Watch.Breach&&!Watch.Kill());
        assert(!Watch.Start(3)&&Watch.Build(Wood,Rock)&&!Watch.Breach&&!Wood);
        Wood=9;
        for(int Level=1;Level<=3;++Level)assert(Watch.Build(Wood,Rock)&&Watch.Fort==Level);
        assert(!Wood&&!Rock&&!Watch.Build(Wood,Rock));
        assert(Watch.Start(3)&&Watch.Repelled==1&&Watch.Warning==9000);
        Watch.Warning=0;assert(Watch.Kill()&&!Watch.Kill()&&Watch.Claim()&&!Watch.Claim());
        assert(Watch.Start(4));Watch.Warning=0;assert(Watch.Kill()&&!Watch.Claim());
        assert(Watch.Start(5));Watch.Warning=0;assert(!Watch.Hit(12345));
    }
    assert(Town.DefendedCount()==10);
    for(int K=0;K<10;++K){
        auto& Unit=Town.Convoy[K].Post;
        int Pay=88,Meals=2,Goods=6;
        assert(!Unit.Hire(Pay,Meals)&&Meals==2&&Pay==88);
        Unit.Dawn();
        assert(!Unit.Train(Pay,Goods)&&!Unit.Prove()&&!Unit.PayRecruit());
        int Empty=0;
        assert(!Unit.Hire(Pay,Empty)&&Pay==88);
        assert(Unit.Hire(Pay,Meals)&&Pay==76&&Meals==1&&!Unit.Prove());
        assert(Unit.Hire(Pay,Meals)&&!Unit.Hire(Pay,Meals)&&Pay==56);
        assert(!Unit.Train(Pay,Empty)&&Pay==56);
        Pay+=4;
        for(int Rank=1;Rank<=3;++Rank){
            const int DelayBefore=Unit.Delay(true),PowerBefore=Unit.Power(false);
            assert(Unit.Train(Pay,Goods)&&Unit.Drill==Rank);
            assert(Unit.Delay(true)<DelayBefore&&Unit.Power(false)>PowerBefore);
        }
        assert(!Goods&&!Pay&&!Unit.Train(Pay,Goods));
        assert(Unit.Prove()&&!Unit.Prove()&&Unit.PayRecruit()&&!Unit.PayRecruit());
        assert(Unit.Start(6));Unit.Warning=0;assert(!Unit.Hit(12345));
    }
    assert(Town.RecruitmentCount()==10);
    DzWorld::Stream Clinics;assert(FinalSave.Save(Clinics));Clinics.Reading=true;
    assert(Restored.Save(Clinics)&&Restored.Mira.RestoredCount()==10&&Restored.Mira.Stretcher);
    for(const auto& Family:Restored.Mira.Convoy)assert(Family.Clinic&&Family.RestMs==4000);
    assert(Restored.Mira.DefendedCount()==10);
    for(const auto& Family:Restored.Mira.Convoy){
        const auto& Watch=Family.Post;
        assert(Watch.Active()&&Watch.Strength==77655&&Watch.Repelled==1&&!Watch.Breach&&Watch.Night==6&&Watch.Guards==2&&Watch.Drill==3&&Watch.Enlist==3);
    }
    for(int K=0;K<10;++K){
        auto& Unit=Town.Convoy[K].Post;
        Unit.Dawn();
        int Iron=8,Wire=4,Bandage=1,Potion=1;
        auto& Foot=Unit.Crew[0];
        auto& Bow=Unit.Crew[2];
        assert(!Unit.Help(0,Bandage,Potion)&&Bandage==1);
        for(int Tier=1;Tier<=2;++Tier){
            assert(Foot.Fit(false,Iron,Wire)&&Foot.Fit(true,Iron,Wire));
            assert(Foot.Weapon==Tier&&Foot.Armour==Tier);
        }
        assert(!Iron&&!Wire&&!Foot.Fit(true,Iron,Wire));
        assert(!Foot.Hurt(100,0,0)&&Foot.Health==50&&!Foot.Hurt(200,0,0));
        Foot.Tick(2200);assert(Foot.Hurt(100,20,30));
        Foot.Tick(1001);assert(Bow.Hurt(110,-200,250));
        assert(Unit.Patient()==0&&!Unit.Ready(2));
        assert(Unit.Help(0,Bandage,Potion)&&!Bandage&&Potion==1&&Unit.Patient()==2);
        assert(Unit.PayRescue()&&!Unit.PayRescue());
        assert(Unit.Start(7)&&Unit.Repelled==0&&Unit.Warning==3000);
        Unit.Dawn();assert(!Bow.Tick(59999)&&Bow.Tick(1)&&Bow.Dead());
        assert(!Unit.Help(2,Bandage,Potion)&&Potion==1);
        int Coins=20,Food=1;
        assert(Unit.Hire(Coins,Food)&&!Coins&&!Food&&Unit.Ready(2));
        assert(Unit.Crew[1].Hurt(100,0,0)&&Unit.Crew[1].Tick(60000));
        assert(Unit.Living()==1);
        Coins=20;Food=1;
        assert(Unit.Hire(Coins,Food)&&Unit.Living()==2&&Foot.Weapon==2);
        assert(Bow.Hurt(100,42,-58)&&Unit.Help(2,Bandage,Potion)&&!Potion&&!Unit.PayRescue());
        Bow.Tick(8000);assert(Bow.Hurt(100,42,-58));Bow.Tick(5432);
    }
    DzWorld::Stream Guards;assert(FinalSave.Save(Guards));Guards.Reading=true;
    assert(Restored.Save(Guards)&&Restored.Mira.RescueCount()==10);
    for(const auto& Family:Restored.Mira.Convoy){
        const auto& Crew=Family.Post.Crew;
        assert(Crew[2].Bleed==54568&&Crew[2].X==42&&Crew[2].Y==-58);
        assert(Crew[0].Armour==2&&Crew[0].Weapon==2);
    }
    for(int K=0;K<10;++K){
        auto& Unit=Town.Convoy[K].Post;
        assert(Unit.Fallen==6&&Unit.Pledge()&&!Unit.Pledge());
        Unit.Hunt(K%2==0);
        if(K%2){assert(!Unit.Settle());Unit.Hunt(false);}
        assert(Unit.Settle()&&!Unit.Settle());
        Unit.Rescue=0;
        assert(Unit.LiftGuard()&&!Unit.LiftGuard()&&Unit.Evac==2);
        Unit.TickGuard(2,501);Unit.TickGuard(2,499);
        assert(Unit.Crew[2].Bleed==54068);
        Unit.Crew[2].X=2310;Unit.Crew[2].Y=-1750;
        int Wait=0;
        assert(Unit.AttendGuard({2676,-1750},Wait,1)<0);
        assert(Unit.AttendGuard({2675,-1750},Wait,1)==2);
        assert(Unit.Evac<0&&Unit.Rescue==1&&Unit.Ready(2)&&Wait==4000);
        assert(Unit.Crew[1].Hurt(100,30,-100));
        assert(Unit.AttendGuard({30,-100},Wait,3999)<0);
        assert(Unit.AttendGuard({30,-100},Wait,1)==1);
    }
    assert(Town.GuardRevengeCount()==10);
    auto& Transport=Town.Convoy[0].Post;
    Transport.Crew[2].Tick(8000);
    assert(Transport.Crew[2].Hurt(100,50,50)&&Transport.LiftGuard()&&Town.Carrying());
    Transport.Crew[2].X=-2510;
    Transport.Revenge=2;
    DzWorld::Stream EvacSave;assert(FinalSave.Save(EvacSave));EvacSave.Reading=true;
    assert(Restored.Save(EvacSave)&&!Restored.Mira.Carrying());
    auto& Dropped=Restored.Mira.Convoy[0].Post;
    assert(Dropped.Revenge==2&&Dropped.Crew[2].X==-2510&&Dropped.Patient()==2);
    assert(Dropped.TickGuard(2,60000)&&Dropped.Crew[2].Dead());
    assert(Transport.TickGuard(2,120000)&&!Town.Carrying());
    Transport.Crew[2].X=0;
    DzWorld::Stream LegacyWard;assert(FinalSave.Save(LegacyWard));
    StripRegional(LegacyWard); // v46
    LegacyWard.Words.erase(LegacyWard.Words.begin()+1,LegacyWard.Words.begin()+41); // v45
    LegacyWard.Words.erase(LegacyWard.Words.begin()+1,LegacyWard.Words.begin()+141); // v44
    LegacyWard.Words.erase(LegacyWard.Words.begin()+1,LegacyWard.Words.begin()+61); // v43
    StripHarness(LegacyWard); // v42
    LegacyWard.Words.erase(LegacyWard.Words.begin()+1,LegacyWard.Words.begin()+51); // v41
    LegacyWard.Words.erase(LegacyWard.Words.begin()+1,LegacyWard.Words.begin()+81); // v40
    LegacyWard.Words.erase(LegacyWard.Words.begin()+1,LegacyWard.Words.begin()+61); // v39
    LegacyWard.Words.erase(LegacyWard.Words.begin()+1,LegacyWard.Words.begin()+31); // v38
    LegacyWard.Words.erase(LegacyWard.Words.begin()+1,LegacyWard.Words.begin()+51); // v37
    LegacyWard.Words.erase(LegacyWard.Words.begin()+1,LegacyWard.Words.begin()+51);
    LegacyWard.Words.erase(LegacyWard.Words.begin()+1,LegacyWard.Words.begin()+71);
    LegacyWard.Words.erase(LegacyWard.Words.begin()+1,LegacyWard.Words.begin()+31);
    LegacyWard.Words.erase(LegacyWard.Words.begin()+1,LegacyWard.Words.begin()+101);
    LegacyWard.Words.erase(LegacyWard.Words.begin()+1,LegacyWard.Words.begin()+81);
    LegacyWard.Words.erase(LegacyWard.Words.begin()+1,LegacyWard.Words.begin()+61);
    LegacyWard.Words.erase(LegacyWard.Words.begin()+1,LegacyWard.Words.begin()+21);
    LegacyWard.Words.erase(LegacyWard.Words.begin()+1,LegacyWard.Words.begin()+11);
    LegacyWard.Words.erase(LegacyWard.Words.begin()+1,LegacyWard.Words.begin()+101);
    LegacyWard.Words.erase(LegacyWard.Words.begin()+1,LegacyWard.Words.begin()+51);
    LegacyWard.Words.erase(LegacyWard.Words.begin()+1,LegacyWard.Words.begin()+21);
    LegacyWard.Words[0]=25;LegacyWard.Reading=true;
    assert(Restored.Save(LegacyWard)&&Dropped.Fallen==4&&!Dropped.Revenge);
    int Money=20,Ration=1;
    assert(Dropped.Hire(Money,Ration)&&Dropped.Fallen==4&&Dropped.Pledge());
    for(int K=0;K<10;++K){
        auto& Family=Town.Convoy[K];
        Family={};
        auto& M=Family.Medic;
        int Budget=25,Rolls=2;
        assert(!M.Hire(false,Budget,Rolls)&&Budget==25&&Rolls==2);
        Family.Clinic=1;
        assert(M.Hire(true,Budget,Rolls)&&!M.Hire(true,Budget,Rolls)&&!Budget&&!Rolls);
        Family.Begin(5,0);
        Family.Bleed[0]=3000;Family.Bleed[1]=1800;Family.Bleed[2]=-1;
        assert(Family.Dispatch(K,5)==1&&Family.Dispatch(K,5,1)==0);
        Family.Carried=1;
        assert(Family.Dispatch(K,5)==0);
        M.Load=0;M.Move({-450,-110});Family.Transport(K,5);
        Family.Risk(501,-1,true);Family.Risk(499,-1,true);
        assert(Family.Bleed[0]==2500&&Family.Bleed[1]==1300&&Family.Get(0).X==-450);
        Family.Carried=-1;
        M.Move(MiraRoad::Infirmary);Family.Transport(K,5);
        assert(!M.Handover(1)&&M.Handover(Family.Attend(1)));
        assert(M.Pay()&&!M.Pay()&&M.Load==-1);
        Family.Stage=3;
        Family.Post.Guards=2;
        assert(Family.Post.Crew[1].Hurt(100,0,0));
        assert(Family.Dispatch(K,5)==4);
        M.Load=4;M.Move({-880,30});Family.Transport(K,5);
        assert(MiraRoad::Gap(Family.Casualty(4,K,5),M.Site())<1.);
        assert(!Family.Post.LiftGuard(M.Load-3));
        assert(!M.ClaimCover()&&!M.Toggle(2,Family.Post)&&!M.Toggle(1,Family.Post));
        assert(M.Toggle(0,Family.Post)&&M.Assigned(0));
        assert(M.Toggle(0,Family.Post)&&!M.Assigned(0)&&M.Toggle(0,Family.Post));
        assert(!M.Hit(true)&&M.Body.Health==92);
        M.Covered=1;
    }
    assert(Town.MedicCount()==10);
    DzWorld::Stream FieldSave;assert(FinalSave.Save(FieldSave));FieldSave.Reading=true;
    assert(Restored.Save(FieldSave)&&Restored.Mira.MedicCount()==10);
    for(int K=0;K<10;++K){
        auto& Family=Restored.Mira.Convoy[K];
        auto& M=Family.Medic;
        assert(M.Load==4&&M.Site().X==-880);
        assert(M.Assigned(0)&&M.Covered&&M.Body.Health==92&&M.Body.Rest==2200);
        M.Move(MiraRoad::Infirmary);Family.Transport(K,5);
        const auto Home=MiraRoad::Goal(K,5),Ward=MiraRoad::At(K,825,120);
        const int Saved=Family.Post.AttendGuard({Ward.X-Home.X,Ward.Y-Home.Y},Family.RestMs,4000);
        assert(Saved==1&&M.Handover(Saved+3)&&!M.Pay()&&Family.Post.Ready(1));
        assert(M.ClaimCover()&&!M.ClaimCover());
        int Coins=25,Bandages=2,Potions=1;
        M.Load=0;M.Covered=1;
        for(int N=0;N<3;++N){
            M.Body.Tick(2200);
            assert(M.Hit(false)==(N==2));
        }
        assert(M.Body.Bleed==60000&&M.Load==-1&&!M.Covered&&Family.Dispatch(K,5)<0);
        assert(!M.Body.Tick(59999)&&M.Treat(Bandages,Potions)&&Bandages==1&&M.Active());
        assert(!M.Hit(false)&&M.Body.Health==100);
        for(int N=0;N<4;++N){M.Body.Tick(8000);M.Hit(false);}
        assert(!M.Lift(false,false)&&!M.Lift(true,true)&&M.Lift(true,false));
        assert(Restored.Mira.Carrying()&&!M.Lift(true,false));
        assert(!M.Tick(1001)&&!M.Tick(999)&&M.Body.Bleed==59000);
        M.Move({0,0});int Delay=0;
        assert(!M.Attend(Delay));
        M.Move(MiraRoad::Infirmary);Delay=1;
        assert(!M.Attend(Delay));Delay=0;
        assert(M.Attend(Delay)&&Delay==4000&&M.Active()&&!Restored.Mira.Carrying());
        assert(!M.Visit()&&!M.Hunt(K,true));
        for(int N=0;N<4;++N){M.Tick(8000);M.Hit(false);}
        assert(M.Lift(true,false)&&!M.Tick(119999)&&M.Tick(1)&&!M.Treat(Bandages,Potions));
        assert(!M.Evacuating&&M.Vigil==1&&M.Visit()&&!M.Visit());
        assert(!M.Hire(true,Coins,Bandages));
        ++Bandages;
        assert(M.Hire(true,Coins,Bandages)&&!M.Cover&&M.Active()&&!M.Pay()&&!M.ClaimCover());
        const bool FirstNight=K%2==0;
        assert(!M.Hunt(K,!FirstNight)&&M.Hunt(K,FirstNight)&&!M.Hunt(K,FirstNight));
        assert(M.Hunt(K,!FirstNight)&&M.Visit()&&!M.Visit()&&M.Vigil==5);
    }
    assert(Restored.Mira.ProtectionCount()==10&&Restored.Mira.VigilCount()==10);
    for(int K=0;K<10;++K){
        auto& Ward=Restored.Mira.Convoy[K];
        int Timber=7,Stone=5,Local=Ward.LocalCost(K),Cloth=Ward.Dressings(K),Medicine=0;
        Ward.Clinic=0;
        assert(!Ward.Expand(Timber,Stone)&&!Ward.Deliver(K,Local,Cloth,Medicine));
        Ward.Clinic=1;Ward.RestMs=4000;
        assert(Ward.Expand(Timber,Stone)&&Ward.RestMs==3000);
        assert(Ward.Expand(Timber,Stone)&&!Timber&&!Stone&&Ward.RestMs==2000);
        Timber=Stone=12;
        assert(!Ward.Expand(Timber,Stone)&&Stone==12&&Timber==12);
        --Local;
        assert(!Ward.Deliver(K,Local,Cloth,Medicine)&&Ward.Delivery==0);
        ++Local;
        assert(Ward.Deliver(K,Local,Cloth,Medicine)&&!Local);
        assert(!Ward.Deliver(K,Local,Cloth,Medicine)&&Cloth==Ward.Dressings(K));
        Medicine=Ward.Remedies(K);
        assert(Ward.Deliver(K,Local,Cloth,Medicine)&&!Cloth&&!Medicine&&Ward.RestMs==1500);
        Cloth=Medicine=10;
        assert(!Ward.Deliver(K,Local,Cloth,Medicine)&&Cloth==10&&Medicine==10);
        auto& Worker=Ward.Medic;
        assert(Worker.Body.Hurt(100,0,0)&&!Worker.TakeByGuard(2,Ward.Post));
        assert(Worker.TakeByGuard(0,Ward.Post)&&!Worker.TakeByGuard(1,Ward.Post));
        assert(!Worker.Lift(true,false)&&!Restored.Mira.Carrying());
        assert(!Worker.Tick(2000)&&Worker.Body.Bleed==59000);
        assert(!Worker.Transfer(true,true)&&Worker.Carrier==0);
        assert(Worker.Transfer(true,false)&&Worker.Carrier<0&&Restored.Mira.Carrying());
        Worker.Evacuating=false;
        assert(Worker.TakeByGuard(1,Ward.Post));
        Worker.Move(MiraRoad::Infirmary);Ward.RestMs=0;
        assert(Worker.Attend(Ward.RestMs)&&!Worker.OnLitter()&&Worker.Active());
        Worker.Tick(8000);
    }
    for(int K=0;K<10;++K){
        auto& Shop=Restored.Mira.Convoy[K].Pharmacy;
        assert(Shop.Doses==2+K%2+(K/2)%2);
        int Fee=19,Meal=1,Sample=Shop.Samples(K);
        assert(!Shop.Hire(Fee,Meal)&&Meal==1);
        ++Fee;assert(Shop.Hire(Fee,Meal)&&!Fee&&!Meal);
        Fee=20;Meal=1;assert(!Shop.Hire(Fee,Meal)&&Fee==20&&Meal==1);
        assert(!Shop.Complete(K,Sample)&&Sample==Shop.Samples(K));
        Shop.Tick(5999);assert(!Shop.Herbs&&Shop.Position().Y>155.);
        Shop.Tick(1);assert(Shop.Herbs==1);
        Shop.Tick(6000);assert(Shop.Herbs==2&&!Shop.Brewed&&Shop.SecondsLeft()==6);
        Shop.Tick(6000);assert(!Shop.Herbs&&Shop.Brewed==1);
        Shop.Tick((Shop.Goal(K)-1)*18000);
        --Sample;assert(!Shop.Complete(K,Sample));
        ++Sample;assert(Shop.Complete(K,Sample)&&!Sample);
        Sample=3;assert(!Shop.Complete(K,Sample)&&Sample==3);
        Shop.Tick(7177);
    }
    assert(Restored.Mira.HerbalistCount()==10);
    {
        MiraRoad::Journey J;
        J.Clinic=1;J.Post.Guards=1;J.Begin(5,0);
        J.Put(0,MiraRoad::Infirmary);J.Bleed[0]=45000;
        J.Medic.Job=1;J.Medic.Move(MiraRoad::Infirmary);
        assert(J.Medic.Body.Hurt(100,0,0)&&J.Post.Crew[0].Hurt(100,0,0));
        assert(J.TreatAtWard({0,0},1)<0&&J.Post.Crew[0].Bleed&&J.Medic.Body.Bleed&&J.Bleed[0]);
        int Wrap=1,Flask=2;
        assert(J.Pharmacy.Deposit(Wrap,Flask)&&!Wrap&&Flask==2);
        assert(J.TreatAtWard({0,0},1)==3&&J.Pharmacy.Doses==0);
        assert(J.Pharmacy.Deposit(Wrap,Flask)&&J.Pharmacy.Deposit(Wrap,Flask)&&!Flask);
        assert(J.TreatAtWard({0,0},3999)<0&&J.Pharmacy.Doses==2);
        assert(J.TreatAtWard({0,0},1)==6&&J.Pharmacy.Doses==1);
        assert(J.TreatAtWard({0,0},4000)==0&&!J.Pharmacy.Doses);
        J.Pharmacy.Hired=1;J.Pharmacy.Tick(360000);
        assert(J.Pharmacy.Doses==16&&J.TreatAtWard({0,0},4000)<0&&J.Pharmacy.Doses==16);
        Wrap=1;assert(!J.Pharmacy.Deposit(Wrap,Flask)&&Wrap==1);
        J.Pharmacy.Doses=15;J.Pharmacy.Tick(18000);assert(J.Pharmacy.Doses==16);
    }
    assert(Restored.Mira.DeliveryCount()==10);
    for(int K=0;K<10;++K){
        auto& Shop=Restored.Mira.Convoy[K].Pharmacy;
        auto& Trip=Shop.Trail;
        auto& Squad=Restored.Mira.Convoy[K].Post;
        assert(!Trip.Toggle(2,Squad)&&Trip.Toggle(0,Squad)&&Trip.Assigned(0));
        assert(Trip.Toggle(1,Squad)&&Trip.Toggle(1,Squad)&&!Trip.Assigned(1));
        for(int N=0;N<3;++N){
            Trip.Patch=N;
            const auto Plant=Trip.Bed(K);
            const auto Spot=MiraRoad::At(K,Plant.X,Plant.Y);
            assert(!MiraRoad::Reserved(Spot.X,Spot.Y)&&DzHabitat::At(Spot.X,Spot.Y)==K);
        }
        assert(Trip.Start(Shop.Position(),false,Shop.Doses)&&!Trip.Claim());
        const int Before=Shop.Doses;
        assert(Trip.Recall()&&!Trip.Finish(Shop.Doses)&&Shop.Doses==Before);
        assert(Trip.Start(Shop.Position(),false,Shop.Doses));
        Trip.Move(Trip.Bed(K));Trip.Phase=2;
        Trip.Gather(K,1500,true);Trip.Gather(K,1,false);
        assert(!Trip.Harvest&&!Trip.Claim());
        Trip.Gather(K,1234,true);
        Shop.Tick(18000);
        assert(Shop.Work==1177&&Shop.Herbs==1&&Shop.Doses==Before);
    }
    auto& Victim=Restored.Mira.Convoy[0].Medic;
    assert(Victim.Body.Hurt(100,0,0)&&Victim.Lift(true,false));
    Victim.Move({-450,-110});
    DzWorld::Stream Vows;assert(Restored.Save(Vows));Vows.Reading=true;
    assert(Restored.Save(Vows)&&!Restored.Mira.Carrying()&&Victim.Body.Bleed==60000);
    assert(Restored.Mira.DeliveryCount()==10&&Restored.Mira.Convoy[0].TreatmentMs()==1500);
    assert(Restored.Mira.HerbalistCount()==10&&Restored.Mira.Convoy[0].Pharmacy.Work==1177);
    assert(Restored.Mira.Convoy[0].Pharmacy.Herbs==1&&Restored.Mira.Convoy[0].Pharmacy.Hired);
    for(int K=0;K<10;++K){
        auto& Shop=Restored.Mira.Convoy[K].Pharmacy;
        auto& Trip=Shop.Trail;
        assert(Trip.Assigned(0)&&Trip.Phase==2&&Trip.Harvest==1234);
        assert(MiraRoad::Gap(Shop.Position(),Trip.Bed(K))<.1);
        Trip.Gather(K,3000+(K%4)*1000-1234,true);
        assert(Trip.Phase==3&&!Trip.Claim());
        const int Before=Shop.Doses;
        Trip.Move(Shop.Garden());
        assert(Trip.Finish(Shop.Doses)&&Shop.Doses==Before+3&&!Trip.Finish(Shop.Doses));
        assert(Trip.Claim()&&!Trip.Claim()&&!Trip.Start(Shop.Garden(),true,10));
        Shop.Tick(90000);
        assert(!Trip.Start(Shop.Garden(),false,10)&&!Trip.Start(Shop.Garden(),true,11));
        assert(Trip.Start(Shop.Garden(),true,10)&&Trip.Recall()&&!Trip.Finish(Shop.Doses));
    }
    assert(Restored.Mira.HerbEscortCount()==10);
    {
        FMiraState Cases;
        for(int K=0;K<10;++K){
            auto& J=Cases.Convoy[K];
            J.Clinic=J.Pharmacy.Hired=J.Post.Guards=J.Medic.Job=1;
            auto& T=J.Pharmacy.Trail;
            assert(!T.Hit(false)&&T.Body.Health==100);
            assert(T.Start(J.Pharmacy.Position(),false,0));
            T.Move(T.Bed(K));T.Phase=2;
            assert(!T.Hit(true)&&T.Body.Health==88);
            for(int N=0;N<3;++N){
                J.TickHerbalist(2200);
                assert(T.Hit(false)==(N==2));
            }
            assert(T.Phase==4&&T.Body.Bleed==60000&&!T.ClaimRescue()&&J.Dispatch(K,5)==6);
            int Rolls=2;
            assert(T.Dress(Rolls)&&!T.Dress(Rolls)&&Rolls==1&&T.Seconds(false)==120);
            assert(!J.LiftHerbalist(2)&&J.LiftHerbalist(0)&&J.Dispatch(K,5)<0);
            assert(!J.TickHerbalist(1001)&&!J.TickHerbalist(999)&&T.Body.Bleed==59500);
            T.Carrier=-1;J.Medic.Load=6;
            assert(!J.LiftHerbalist(0)&&T.Seconds(true)==238);
            J.Medic.Move({573,975});J.Transport(K,5);
            assert(T.Site().Y==975);
        }
        DzWorld::Stream Wounds;Cases.Save(Wounds,33);Wounds.Reading=true;
        FMiraState Again;Again.Save(Wounds,33);assert(Wounds.Good&&Wounds.Offset==Wounds.Words.size());
        for(int K=0;K<10;++K){
            auto& J=Again.Convoy[K];
            auto& T=J.Pharmacy.Trail;
            assert(T.Dressed&&T.Body.Bleed==59500&&J.Medic.Load==6);
            J.Medic.Move(MiraRoad::Infirmary);J.Transport(K,5);
            assert(J.TreatAtWard({0,0},1)<0&&T.Body.Bleed&&!T.Rescue);
            J.Pharmacy.Doses=1;
            assert(J.TreatAtWard({0,0},1)==7&&J.Medic.Handover(6));
            assert(!T.Phase&&T.Body.Health==100&&!J.Pharmacy.Doses&&T.ClaimRescue()&&!T.ClaimRescue());
            assert(T.Start(J.Pharmacy.Position(),false,0)&&T.Body.Hurt(100,0,0));
            assert(!J.TickHerbalist(59999)&&J.TickHerbalist(1)&&!J.Pharmacy.Hired&&T.Body.Dead());
            int Fee=20,Food=1;
            assert(J.Pharmacy.Hire(Fee,Food)&&T.Body.Health==100&&!T.ClaimRescue());
        }
        assert(Again.HerbRescueCount()==10);
    }
    {
        FMiraState Heroes;
        for(int K=0;K<10;++K){
            auto& J=Heroes.Convoy[K];
            auto& T=J.Pharmacy.Trail;
            J.Post.Guards=J.Medic.Job=J.Pharmacy.Hired=J.Clinic=1;
            assert(!T.Swear()&&!T.TrackKill(true)&&!T.PayVengeance());
            assert(T.Start(T.Bed(K),false,0)&&T.Body.Hurt(100,0,0));
            if(K%2)J.Medic.Load=6;else assert(J.LiftHerbalist(0));
            Heroes.Stretcher=0;
            assert(!Heroes.LiftHerbalist(K));
            Heroes.Stretcher=1;
            Heroes.Convoy[(K+1)%10].Carried=0;
            assert(!Heroes.LiftHerbalist(K));
            Heroes.Convoy[(K+1)%10].Carried=-1;
            assert(K%2?J.Medic.Load==6:T.Carrier==0);
            assert(Heroes.LiftHerbalist(K)&&Heroes.Carrying()&&T.Hero&&T.Carrier==-1&&J.Medic.Load==-1);
            assert(!J.LiftHerbalist(0)&&J.Dispatch(K,5)<0&&T.Seconds(false)==120);
            assert(!J.TickHerbalist(2000)&&T.Body.Bleed==59000);
            T.Hero=false;
            assert(!Heroes.Carrying()&&J.Dispatch(K,5)==6&&Heroes.LiftHerbalist(K));
            T.Move(MiraRoad::Infirmary);
            assert(J.TreatAtWard({0,0},1)<0&&T.Hero);
            J.Pharmacy.Doses=1;
            assert(J.TreatAtWard({0,0},1)==7&&!Heroes.Carrying());
            assert(T.Start(T.Bed(K),false,0)&&T.Body.Hurt(100,0,0)&&Heroes.LiftHerbalist(K));
            T.Move({-4500.,100.});
            assert(J.TickHerbalist(120000)&&!Heroes.Carrying()&&T.Vengeance==1&&T.Grave().X==-4500.);
            int Coins=20,Food=1;
            assert(J.Pharmacy.Hire(Coins,Food)&&T.Swear()&&!T.Swear());
            T.Move({573,155});T.MarkLoss();
            assert(T.Grave().X==-4500.&&T.TrackKill(false)&&!T.TrackKill(false)&&!T.PayVengeance());
        }
        DzWorld::Stream Graves;Heroes.Save(Graves,34);Graves.Reading=true;
        FMiraState Returned;Returned.Save(Graves,34);assert(Graves.Good&&Graves.Offset==Graves.Words.size());
        for(auto& J:Returned.Convoy){
            auto& T=J.Pharmacy.Trail;
            assert(T.Grave().X==-4500.&&T.TrackKill(true)&&!T.TrackKill(true));
            assert(T.PayVengeance()&&!T.PayVengeance());
        }
        assert(Returned.HerbVengeanceCount()==10);
        auto& First=Returned.Convoy[0];
        auto& Trail=First.Pharmacy.Trail;
        assert(Trail.Start({573,975},false,0)&&Trail.Body.Hurt(100,0,0)&&Returned.LiftHerbalist(0));
        DzWorld::Stream CarrySave;Returned.Save(CarrySave,34);CarrySave.Reading=true;
        Heroes.Save(CarrySave,34);
        assert(CarrySave.Good&&!Heroes.Carrying()&&Heroes.Convoy[0].Dispatch(0,5)==6);
        assert(Heroes.Convoy[0].Pharmacy.Trail.Site().Y==975);
        assert(First.TickHerbalist(120000)&&Trail.Vengeance==5);
        DzWorld::Stream OldLoss;Returned.Save(OldLoss,33);OldLoss.Reading=true;
        Heroes.Save(OldLoss,33);
        assert(OldLoss.Good&&Heroes.Convoy[0].Pharmacy.Trail.Vengeance==1);
        assert(Heroes.Convoy[0].Pharmacy.Trail.Grave().Y==975);
    }
    {
        FMiraState Beds;
        for(int K=0;K<10;++K){
            auto& J=Beds.Convoy[K];
            auto& Store=J.Pharmacy;
            auto& Plot=Store.Plot;
            int Beams=9,Blocks=6,Local=Plot.Cost(K);
            assert(!Plot.Build(false,Beams,Blocks)&&!Plot.Sow(K,true,true,Local));
            J.Clinic=Store.Hired=1;
            assert(Plot.Build(true,Beams,Blocks)&&Beams==7&&Blocks==5);
            assert(!Plot.Sow(K,false,true,Local)&&!Plot.Sow(K,true,false,Local));
            --Local;assert(!Plot.Sow(K,true,true,Local));++Local;
            assert(Plot.Sow(K,true,true,Local)&&!Local&&!Plot.Claim(K));
            Local=10;assert(!Plot.Sow(K,true,true,Local)&&Local==10);
            Store.Tick(18000);
            assert(Plot.Growth==36000&&Store.Doses==1);
            assert(Plot.Build(true,Beams,Blocks)&&Plot.GrowMs()==12000);
            Store.Trail.Phase=1;Store.Tick(50000);Store.Trail.Phase=0;
            assert(Plot.Growth==36000);
            Store.Tick(12000+6001);
            assert(Plot.Working()&&Plot.Process==6001&&!Plot.Strong);
        }
        DzWorld::Stream Harvest;Beds.Save(Harvest,35);Harvest.Reading=true;
        FMiraState Back;Back.Save(Harvest,35);
        assert(Harvest.Good&&Harvest.Offset==Harvest.Words.size());
        for(int K=0;K<10;++K){
            auto& J=Back.Convoy[K];
            auto& Store=J.Pharmacy;
            auto& Plot=Store.Plot;
            assert(Plot.Level==2&&Plot.Process==6001&&Plot.Planted);
            Store.Tick(5999);
            assert(Plot.Strong==2&&Plot.Produced==1&&Store.Doses==1);
            J.Post.Guards=1;
            assert(J.TreatAtWard({0,0},1)<0&&Plot.Strong==2);
            assert(J.Post.Crew[0].Hurt(100,0,0)&&J.TreatAtWard({0,0},1)==3);
            assert(J.RestMs==2000&&Plot.Strong==1&&Store.Doses==1);
            J.Medic.Job=1;J.Medic.Move(MiraRoad::Infirmary);
            assert(J.Medic.Body.Hurt(100,0,0)&&J.TreatAtWard({0,0},1999)<0);
            assert(J.TreatAtWard({0,0},1)==6&&!Plot.Strong&&Store.Doses==1);
            int Wood=4,Stone=3;
            assert(Plot.Build(true,Wood,Stone)&&!Wood&&!Stone&&Plot.Level==3);
            Wood=Stone=12;assert(!Plot.Build(true,Wood,Stone)&&Wood==12&&Stone==12);
            Store.Doses=16;Store.Tick(30000);
            assert(Plot.Strong==4&&Store.Available()==20);
            Store.Tick(90000);
            assert(Plot.Strong==12&&Plot.Full()&&Plot.Claim(K)&&!Plot.Claim(K));
        }
        assert(Back.GardenCount()==10);
        DzWorld::Stream PaidPlots;Back.Save(PaidPlots,35);PaidPlots.Reading=true;
        Beds.Save(PaidPlots,35);
        assert(Beds.GardenCount()==10&&Beds.Convoy[0].Pharmacy.Plot.Strong==12);
    }
    {
        FMiraState SiegeCases;
        for(int K=0;K<10;++K){
            auto& Family=SiegeCases.Convoy[K];
            auto& Beds=Family.Pharmacy.Plot;
            assert(!Beds.BeginRaid());
            Beds.Level=1+K%3;Beds.Planted=1;Beds.Strong=4;
            assert(!Beds.Toggle(0,Family.Post));
            Family.Post.Guards=2;
            assert(Beds.Toggle(0,Family.Post)&&Beds.Toggle(1,Family.Post)&&!Beds.Toggle(2,Family.Post));
            assert(Family.Post.Start(1)&&Beds.BeginRaid());
            assert(!Beds.Trample(2000,true)&&Beds.Damage==1000);
        }
        DzWorld::Stream DamageSave;SiegeCases.Save(DamageSave,36);DamageSave.Reading=true;
        FMiraState Back;Back.Save(DamageSave,36);
        assert(DamageSave.Good&&DamageSave.Offset==DamageSave.Words.size());
        for(int K=0;K<10;++K){
            auto& Family=Back.Convoy[K];
            auto& Beds=Family.Pharmacy.Plot;
            auto& Watch=Family.Post;
            assert(Beds.Siege&&Beds.Cover==3&&Beds.Damage==1000);
            assert(Beds.EndRaid(true)&&Beds.ClaimDefense()&&!Beds.ClaimDefense());
            int Wood=20,Rock=20,Local=0;
            assert(Beds.BeginRaid()&&!Beds.Build(true,Wood,Rock));
            Beds.Growth=500;Beds.Process=300;
            assert(!Beds.Trample(Beds.Durability()-1,false)&&Beds.Trample(1,false));
            assert(!Beds.EndRaid(true)&&Beds.Ruined()&&!Beds.BeginRaid());
            assert(!Beds.Growth&&!Beds.Process&&Beds.Strong==4&&Beds.Planted);
            assert(!Beds.Build(true,Wood,Rock)&&!Beds.Repair(K,Watch,Wood,Rock,Local));
            Watch.Dawn();
            assert(!Beds.Repair(K,Watch,Wood,Rock,Local)&&Wood==20&&Rock==20);
            Local=10;
            assert(Beds.Repair(K,Watch,Wood,Rock,Local)&&Beds.ClaimRepair()&&!Beds.ClaimRepair());
            assert(Wood==19-Beds.Level&&Rock==20-Beds.Level&&Local==10-Beds.RepairCost(K));
            assert(Beds.BeginRaid()&&Beds.Trample(30000,false)&&!Beds.EndRaid(false));
            assert(Beds.Repair(K,Watch,Wood,Rock,Local)&&!Beds.ClaimRepair()&&!Beds.Ruined());
        }
        assert(Back.GardenRaidCount()==20);
    }
    {
        FMiraState Works;
        for(int K=0;K<10;++K){
            auto& Family=Works.Convoy[K];
            auto& G=Family.Pharmacy.Plot;
            int W=4,S=2,L=G.RepairCost(K);
            assert(!G.Fortify(false,K,Family.Post,W,S,L)&&!G.NeedsWork(Family.Post));
            G.Level=1+K%3;
            assert(G.Fortify(false,K,Family.Post,W,S,L)&&W==1&&S==1);
            assert(!G.Fortify(false,K,Family.Post,W,S,L)&&!G.ClaimSecurity());
            assert(G.Fortify(true,K,Family.Post,W,S,L)&&!W&&!S&&!L);
            assert(G.ClaimSecurity()&&!G.ClaimSecurity());
            assert(Family.Post.Start(1)&&G.BeginRaid());
            assert(!G.AttackBeds(2500,false)&&G.DelayMs==3500&&!G.Trap&&G.Fence==12000);
        }
        DzWorld::Stream WallSave;Works.Save(WallSave,37);WallSave.Reading=true;
        FMiraState Loaded;Loaded.Save(WallSave,37);
        assert(WallSave.Good&&WallSave.Offset==WallSave.Words.size()&&Loaded.SecurityCount()==10);
        for(auto& Family:Loaded.Convoy){
            auto& G=Family.Pharmacy.Plot;
            assert(G.DelayMs==3500&&!G.AttackBeds(15501,false)&&!G.Fence&&G.Damage==1);
            assert(G.EndRaid(true)&&!G.Mend(8000,Family.Post));
            Family.Post.Dawn();
            assert(G.NeedsWork(Family.Post)&&!G.Mend(7999,Family.Post));
            assert(G.Mend(1,Family.Post)&&G.Fence==12000&&!G.Trap);
            assert(G.Mend(8000,Family.Post)&&G.Trap==1&&!G.NeedsWork(Family.Post)&&!G.ClaimSecurity());
            assert(G.BeginRaid()&&G.AttackBeds(18000+G.Durability(),false));
            assert(!G.EndRaid(false)&&!G.NeedsWork(Family.Post));
        }
    }
    {
        FMiraState Fortified;
        for(int K=0;K<10;++K){
            auto& Family=Fortified.Convoy[K];
            auto& G=Family.Pharmacy.Plot;
            G.Level=1;
            int W=10,S=6,L=2*(2*G.RepairCost(K)+1);
            assert(!G.Upgrade(true,K,Family.Post,W,S,L));
            G.Fence=12000;G.Trap=1;
            int Empty=0;
            assert(!G.Upgrade(false,K,Family.Post,W,S,Empty)&&W==10&&S==6);
            assert(G.Upgrade(false,K,Family.Post,W,S,L)&&G.Fence==18000);
            assert(G.Upgrade(true,K,Family.Post,W,S,L)&&G.SpikeDamage()==46&&!G.ClaimUpgrade(K));
            assert(G.Upgrade(K%2==0,K,Family.Post,W,S,L)&&G.ClaimUpgrade(K)&&!G.ClaimUpgrade(K));
            assert(G.Upgrade(K%2!=0,K,Family.Post,W,S,L)&&!W&&!S&&!L);
            assert(G.Fence==24000&&G.SpikeDamage()==70);
            int Spare=20;
            assert(!G.Upgrade(false,K,Family.Post,Spare,Spare,Spare)&&Spare==20);
            assert(G.BeginRaid()&&!G.AttackBeds(6500,false)&&G.Fence==23500&&!G.Trap);
        }
        DzWorld::Stream Iron;Fortified.Save(Iron,38);Iron.Reading=true;
        FMiraState Loaded;Loaded.Save(Iron,38);
        assert(Iron.Good&&Iron.Offset==Iron.Words.size()&&Loaded.UpgradeCount()==10);
        for(auto& Family:Loaded.Convoy){
            auto& G=Family.Pharmacy.Plot;
            assert(G.Fence==23500&&!G.Trap&&G.SpikeDamage()==70&&G.EndRaid(true));
            assert(G.Mend(8000,Family.Post)&&G.Fence==24000);
            assert(G.Mend(8000,Family.Post)&&G.Trap==1&&G.SpikeDamage()==70);
        }
        DzNight::Enemy Beast;
        Beast.Health=80;
        const float Hit=float(Loaded.Convoy[0].Pharmacy.Plot.SpikeDamage());
        assert(!Beast.wound(Hit,false)&&Beast.Health==10);
        assert(Beast.wound(Hit,false)&&!Beast.Health);
        DzNight::Enemy Revenant;
        Revenant.Health=1;Revenant.Ability=DzNight::Gift::Revive;
        assert(!Revenant.wound(Hit,false)&&Revenant.Returned&&Revenant.Health>0);
    }
    {
        FMiraState Modules;
        for(int K=0;K<10;++K){
            auto& Family=Modules.Convoy[K];
            auto& G=Family.Pharmacy.Plot;
            G.Level=1;G.Trap=1;
            int Metal=4,Wire=4,Local=0;
            assert(!G.Assemble(1,K,Family.Post,Metal,Wire,Local)&&Metal==4&&Wire==4);
            Local=3*G.RepairCost(K);
            for(int N=0;N<3;++N){
                assert(G.Assemble(1+(K+N)%3,K,Family.Post,Metal,Wire,Local));
                assert(G.ClaimWorkshop(K)==(N==1));
            }
            assert(!Metal&&!Wire&&!Local&&G.Modules==14);
            assert(G.Assemble(0,K,Family.Post,Metal,Wire,Local));
            assert(G.Assemble(1,K,Family.Post,Metal,Wire,Local)&&G.BeginRaid());
            assert(!G.Assemble(2,K,Family.Post,Metal,Wire,Local));
            assert(G.Avoid(100,0,1,false)&&!G.Avoid(100,0,1,true));
            assert(!G.AttackBeds(50,false)&&G.Trap&&G.Damage==50);
            G.EndRaid(false);
            assert(G.BeginRaid()&&G.Avoid(100,40,-1,false)&&!G.Avoid(2500,40,-1,false));
            assert(!G.AttackBeds(1,false)&&!G.Trap&&G.PoisonTick(999)==0);
        }
        DzWorld::Stream Mix;Modules.Save(Mix,39);Mix.Reading=true;
        FMiraState Back;Back.Save(Mix,39);
        assert(Mix.Good&&Mix.Offset==Mix.Words.size()&&Back.WorkshopCount()==10);
        for(auto& Family:Back.Convoy){
            auto& G=Family.Pharmacy.Plot;
            assert(G.Modules==14&&G.Kind==1&&G.PoisonTick(1)==8&&G.PoisonTick(4000)==32&&!G.PoisonTick(1));
            G.EndRaid(false);
            int W=0,M=0,L=0;
            assert(G.Mend(8000,Family.Post)&&G.Assemble(2,0,Family.Post,M,W,L));
            assert(G.BeginRaid()&&!G.AttackBeds(1,false)&&G.DelayMs==9999&&G.Impact()==11);
            G.EndRaid(false);
            assert(G.Mend(8000,Family.Post)&&G.Assemble(3,0,Family.Post,M,W,L));
            assert(G.BeginRaid()&&!G.AttackBeds(1,false)&&G.DelayMs==2999&&G.Impact()==57);
        }
    }
    {
        FMiraState Packs;
        for(int K=0;K<10;++K){
            auto& Family=Packs.Convoy[K];
            auto& G=Family.Pharmacy.Plot;
            G.Level=1;G.Trap=1;G.Kind=K%4;
            int Goods=0;
            assert(!G.Conceal(K,Family.Post,Goods)&&G.Recognition()==45);
            assert(G.BeginRaid()&&G.Avoid(100,0,1,false)&&G.SideStep==1);
            assert(!G.Avoid(100,0,1,true)&&G.Familiar[G.Kind]==1&&G.Recognition()==60);
            assert(!G.Familiar[(G.Kind+1)%4]);
            G.EndRaid(false);
            assert(G.BeginRaid()&&G.Avoid(100,0,1,false)&&G.SideStep==4);
            assert(!G.Sabotage(1000,true)&&!G.Sabotage(100,false)&&!G.BreakMs);
            assert(!G.Sabotage(1499,true)&&G.BreakMs==1499);
        }
        DzWorld::Stream CoverSave;Packs.Save(CoverSave,40);CoverSave.Reading=true;
        FMiraState Loaded;Loaded.Save(CoverSave,40);
        assert(CoverSave.Good&&CoverSave.Offset==CoverSave.Words.size());
        for(int K=0;K<10;++K){
            auto& Family=Loaded.Convoy[K];
            auto& G=Family.Pharmacy.Plot;
            assert(G.Sabotage(1,true)&&G.BrokenTrap&&!G.Trap&&!G.DelayMs&&!G.MaskJob);
            G.EndRaid(false);
            assert(G.Mend(8000,Family.Post)&&!G.BrokenTrap&&!G.Trap);
            assert(G.Mend(8000,Family.Post)&&G.Trap==1);
            int Goods=2*G.RepairCost(K);
            assert(G.Conceal(K,Family.Post,Goods)&&!G.Conceal(K,Family.Post,Goods)&&Goods==G.RepairCost(K));
            assert(G.Recognition()==35&&G.BeginRaid()&&!G.Avoid(100,40,1,false));
            assert(!G.AttackBeds(100,false)&&!G.HiddenTrap&&!G.Trap&&G.MaskJob==1);
            assert(G.ClaimMask()&&!G.ClaimMask());
            G.EndRaid(true);
            assert(G.Mend(8000,Family.Post)&&G.BeginRaid()&&G.Avoid(100,0,1,false));
            assert(!G.Sabotage(4600,false)&&!G.Sabotage(1500,true));
            assert(G.SideStep==3&&G.Trap==1&&G.Familiar[G.Kind]==3);
        }
        assert(Loaded.MaskCount()==10);
    }
    {
        FMiraState Ambushes;
        for(int K=0;K<10;++K){
            auto& Family=Ambushes.Convoy[K];
            auto& G=Family.Pharmacy.Plot;
            G.Level=1;G.Trap=1;G.Kind=K%4;
            int Food=2,Wood=1,Local=3*G.RepairCost(K);
            assert(!G.PrepareLure(false,K,Family.Post,Food,Local)&&Food==2);
            assert(G.Conceal(K,Family.Post,Local));
            assert(G.PrepareLure(false,K,Family.Post,Food,Local)&&G.Attraction()==75);
            assert(!G.PrepareLure(false,K,Family.Post,Food,Local)&&Food==1);
            assert(G.PrepareLure(true,K,Family.Post,Wood,Local)&&G.Attraction()==100&&!Local&&!Wood);
            assert(G.BeginRaid()&&G.Scent(99)&&G.LurePoint().X==420);
            assert(!G.Scent(0)&&G.FollowLure(700,true)&&!G.Decoy&&G.LurePoint().X==475);
        }
        DzWorld::Stream TrailSave;Ambushes.Save(TrailSave,41);TrailSave.Reading=true;
        FMiraState Loaded;Loaded.Save(TrailSave,41);
        assert(TrailSave.Good&&TrailSave.Offset==TrailSave.Words.size());
        for(auto& Family:Loaded.Convoy){
            auto& G=Family.Pharmacy.Plot;
            assert(G.LureMs==700&&G.LurePhase==2&&G.Bait);
            assert(!G.FollowLure(1500,true)&&G.SideStep==3&&!G.Bait&&!G.ClaimLure());
            assert(!G.AttackBeds(50,false)&&!G.Trap&&G.MaskJob==1);
            assert(G.ClaimLure()&&!G.ClaimLure()&&G.Familiar[G.Kind]==1);
        }
        assert(Loaded.LureCount()==10);
        MiraRoad::HerbGarden Blank;
        Blank.Level=Blank.Trap=Blank.HiddenTrap=Blank.Decoy=1;
        assert(Blank.BeginRaid()&&Blank.Attraction()==60&&!Blank.Scent(60)&&!Blank.Scent(0));
        Blank.EndRaid(false);
        Blank.Bait=1;
        assert(Blank.BeginRaid()&&Blank.Scent(74)&&Blank.FollowLure(5999,false));
        assert(!Blank.FollowLure(1,false)&&Blank.LurePhase==3);
        assert(!Blank.AttackBeds(100,false)&&!Blank.ClaimLure());
    }
    {
        FMiraState Tricks;
        for(int K=0;K<10;++K){
            auto& Family=Tricks.Convoy[K];
            auto& G=Family.Pharmacy.Plot;
            G.Level=G.HiddenTrap=G.Trap=1;
            const bool Fake=K%2!=0;
            int Material=7,Local=4*G.RepairCost(K)+1,Empty=0;
            assert(!G.RefineLure(Fake,K,Family.Post,Material,Local));
            assert(G.PrepareLure(Fake,K,Family.Post,Material,Local));
            assert(G.BeginRaid()&&!G.Scent(99,K)&&!G.ClaimTrick());
            assert(G.SeenLure[int(Fake)]==1&&!G.SeenLure[int(!Fake)]);
            assert(!G.Scent(0,K)&&G.SeenLure[int(Fake)]==1);
            G.EndRaid(false);
            assert(G.PrepareLure(Fake,K,Family.Post,Material,Local));
            assert(!G.RefineLure(Fake,K,Family.Post,Material,Empty)&&Material==5);
            assert(G.RefineLure(Fake,K,Family.Post,Material,Local)&&G.Appeal(Fake)==(Fake?55:70));
            assert(G.RefineLure(Fake,K,Family.Post,Material,Local)&&!Material&&!Local);
            assert(!G.RefineLure(Fake,K,Family.Post,Material,Local));
            assert(G.BeginRaid()&&G.Scent(0,K)&&G.TrickAttempt&&!G.ClaimTrick());
            if(Fake)assert(G.FollowLure(500,true));
        }
        DzWorld::Stream Wit;Tricks.Save(Wit,43);Wit.Reading=true;
        FMiraState Back;Back.Save(Wit,43);
        assert(Wit.Good&&Wit.Offset==Wit.Words.size());
        for(int K=0;K<10;++K){
            auto& G=Back.Convoy[K].Pharmacy.Plot;
            assert(G.LureTier[K%2]==2&&G.SeenLure[K%2]==2&&G.TrickAttempt);
            assert(!G.FollowLure(300,true)&&!G.ClaimTrick());
            assert(!G.AttackBeds(100,false)&&G.ClaimTrick()&&!G.ClaimTrick());
            G.EndRaid(true);
            assert(G.LureTier[K%2]==2&&G.Appeal(K%2!=0)==(K%2?50:65));
        }
        assert(Back.TrickCount()==10);
        MiraRoad::HerbGarden Miss;
        Miss.Level=Miss.Trap=Miss.HiddenTrap=Miss.Bait=Miss.LureTier[0]=1;
        assert(Miss.BeginRaid()&&Miss.Scent(0,0)&&!Miss.TrickAttempt);
        assert(!Miss.FollowLure(6000,false)&&!Miss.AttackBeds(100,false)&&!Miss.ClaimTrick());
    }
    {
        FMiraState Patterns;
        for(int K=0;K<10;++K){
            auto& Family=Patterns.Convoy[K];
            auto& G=Family.Pharmacy.Plot;
            const int I=1-K%2;
            G.Level=G.HiddenTrap=G.Trap=1;
            G.LureTier[I]=2;
            int Material=2,Local=2*G.RepairCost(K);
            assert(G.PrepareLure(I!=0,K,Family.Post,Material,Local));
            assert(G.BeginRaid()&&!G.Scent(99,K,40)&&!G.ChangePattern(I!=0,Family.Post));
            G.EndRaid(false);
            assert(G.SeenLure[I]==1&&!G.LessKnown(I));
            assert(G.ChangePattern(I!=0,Family.Post)&&G.Pattern(I)==I+2&&G.LessKnown(I));
            assert(G.Appeal(I!=0)==(I?80:95)&&G.LureTier[I]==2);
            assert(G.PrepareLure(I!=0,K,Family.Post,Material,Local));
            assert(G.BeginRaid()&&G.Scent(0,K,41)&&G.ConfuseAttempt);
            if(I)assert(G.FollowLure(100,true));
        }
        DzWorld::Stream Trail;Patterns.Save(Trail,44);Trail.Reading=true;
        FMiraState Back;Back.Save(Trail,44);
        assert(Trail.Good&&Trail.Offset==Trail.Words.size());
        for(int K=0;K<10;++K){
            auto& Family=Back.Convoy[K];
            auto& G=Family.Pharmacy.Plot;
            const int I=1-K%2;
            assert(G.Pattern(I)==I+2&&G.AgeFrom[I]==40&&G.AgeFrom[I+2]==41);
            assert(!G.FollowLure(100,true)&&!G.ClaimConfusion());
            assert(!G.AttackBeds(50,false)&&G.ClaimConfusion()&&!G.ClaimConfusion());
            G.EndRaid(true);
            G.FadeLures(43);assert(!G.SeenLure[I]&&G.SeenLure[I+2]==1);
            G.FadeLures(44);assert(!G.SeenLure[I+2]);
            assert(G.ChangePattern(I!=0,Family.Post)&&G.ChangePattern(I!=0,Family.Post)&&G.Pattern(I)==I);
        }
        assert(Back.ConfusionCount()==10);
        MiraRoad::HerbGarden Legacy;
        Legacy.SeenLure[0]=3;Legacy.FadeLures(101);
        Legacy.FadeLures(103);assert(Legacy.SeenLure[0]==3);
        Legacy.FadeLures(107);assert(Legacy.SeenLure[0]==1);
        Legacy.FadeLures(110);assert(!Legacy.SeenLure[0]);
    }
    {
        FMiraState Hunts;
        DzEco::World Wild;Wild.seedHunts();
        assert(Wild.used<=DzEco::HuntBase);
        bool Seen[DzNight::Count]{};
        for(int K=0;K<10;++K){
            auto& H=Hunts.Great[K];
            assert(!H.Accept(K,1,50)&&!H.Claim(0));
            for(int Tier=0;Tier<2;++Tier){
                const int Id=H.Species(K,Tier),Slot=DzEco::Quarry(K);
                const auto Place=H.Lair(K,Tier);
                assert(Id>=4&&Id<DzNight::Count&&!Seen[Id]);Seen[Id]=true;
                assert(DzHabitat::At(Place.x,Place.y)==K);
                assert(H.Accept(K,Tier,50)&&!H.Accept(K,Tier,50)&&H.Active()==Tier);
                assert(H.Level[Tier]>=DzHabitat::Low(K)&&H.Level[Tier]<=DzHabitat::High(K)+5*Tier);
                Wild.summon(K,Id,Tier+1,H.Level[Tier],{float(Place.x),float(Place.y)});
                assert(Wild.ready(Slot)&&Wild.claim(Slot)&&!Wild.claim(Slot));
                const auto& Beast=Wild.animals[Slot].brain;
                auto Ordinary=Beast;Ordinary.HuntRank=0;
                assert(Beast.profile().HP==Ordinary.profile().HP*(Tier+2));
                if(Tier){
                    auto Angry=Beast;Angry.Health=1;
                    assert(Angry.profile().Speed>Beast.profile().Speed&&Angry.profile().Recovery<Beast.profile().Recovery);
                    assert(Angry.profile().Warning==Beast.profile().Warning);
                }
                assert(!H.Slay(K,0,Id)&&!H.Slay(K,Tier+1,Id+1));
                Wild.die(Slot,{});assert(!Wild.ready(Slot));
                if(!Tier){
                    assert(H.Slay(K,1,Id)&&!H.Slay(K,1,Id)&&!H.Accept(K,1,50));
                    assert(H.Claim(0)&&!H.Claim(0));
                }
            }
        }
        DzWorld::Stream Trophies;Hunts.Save(Trophies,45);Trophies.Reading=true;
        FMiraState Back;Back.Save(Trophies,45);
        assert(Trophies.Good&&Trophies.Offset==Trophies.Words.size()&&Back.GreatCount()==10);
        for(int K=0;K<10;++K){
            auto& H=Back.Great[K];
            assert(H.Active()==1&&H.Level[1]==Hunts.Great[K].Level[1]);
            assert(H.Slay(K,2,H.Species(K,1))&&H.Claim(1)&&!H.Claim(1)&&H.Active()==-1);
        }
        assert(Back.GreatCount()==20);
    }
    auto PriorWard=Vows;
    StripRegional(PriorWard); // v46
    PriorWard.Offset=0;PriorWard.Words[0]=45;
    assert(Restored.Save(PriorWard)&&Restored.WithMira&&!Restored.Gear.ArmourCut);
    PriorWard.Words.erase(PriorWard.Words.begin()+1,PriorWard.Words.begin()+41); // v45
    PriorWard.Offset=0;PriorWard.Words[0]=44;
    assert(Restored.Save(PriorWard)&&!Restored.Mira.GreatCount());
    for(const auto& FamilyHunt:Restored.Mira.Great)assert(FamilyHunt.Active()==-1);
    PriorWard.Words.erase(PriorWard.Words.begin()+1,PriorWard.Words.begin()+141); // v44
    PriorWard.Offset=0;PriorWard.Words[0]=43;
    assert(Restored.Save(PriorWard)&&!Restored.Mira.ConfusionCount());
    PriorWard.Words.erase(PriorWard.Words.begin()+1,PriorWard.Words.begin()+61); // v43
    PriorWard.Offset=0;PriorWard.Words[0]=42;
    assert(Restored.Save(PriorWard)&&!Restored.Mira.TrickCount());
    StripHarness(PriorWard); // v42
    PriorWard.Offset=0;PriorWard.Words[0]=41;
    assert(Restored.Save(PriorWard)&&Restored.WithMira);
    PriorWard.Words.erase(PriorWard.Words.begin()+1,PriorWard.Words.begin()+51); // v41
    PriorWard.Offset=0;PriorWard.Words[0]=40;
    assert(Restored.Save(PriorWard)&&!Restored.Mira.LureCount());
    for(const auto& Family:Restored.Mira.Convoy)assert(!Family.Pharmacy.Plot.Attraction());
    PriorWard.Words.erase(PriorWard.Words.begin()+1,PriorWard.Words.begin()+81); // v40
    PriorWard.Offset=0;PriorWard.Words[0]=39;
    assert(Restored.Save(PriorWard)&&!Restored.Mira.MaskCount());
    for(const auto& Family:Restored.Mira.Convoy)assert(!Family.Pharmacy.Plot.HiddenTrap&&!Family.Pharmacy.Plot.Familiar[0]);
    PriorWard.Words.erase(PriorWard.Words.begin()+1,PriorWard.Words.begin()+61); // v39
    PriorWard.Offset=0;PriorWard.Words[0]=38;
    assert(Restored.Save(PriorWard)&&!Restored.Mira.WorkshopCount());
    for(const auto& Family:Restored.Mira.Convoy)assert(!Family.Pharmacy.Plot.Kind&&!Family.Pharmacy.Plot.Modules);
    PriorWard.Words.erase(PriorWard.Words.begin()+1,PriorWard.Words.begin()+31); // v38
    PriorWard.Offset=0;PriorWard.Words[0]=37;
    assert(Restored.Save(PriorWard)&&!Restored.Mira.UpgradeCount());
    for(const auto& Family:Restored.Mira.Convoy)assert(!Family.Pharmacy.Plot.Rails&&!Family.Pharmacy.Plot.Spikes);
    PriorWard.Words.erase(PriorWard.Words.begin()+1,PriorWard.Words.begin()+51); // v37
    PriorWard.Offset=0;PriorWard.Words[0]=36;
    assert(Restored.Save(PriorWard)&&!Restored.Mira.SecurityCount());
    for(const auto& Family:Restored.Mira.Convoy)assert(Family.Pharmacy.Plot.Fence==-1&&Family.Pharmacy.Plot.Trap==-1);
    PriorWard.Words.erase(PriorWard.Words.begin()+1,PriorWard.Words.begin()+51);
    PriorWard.Offset=0;PriorWard.Words[0]=35;
    assert(Restored.Save(PriorWard)&&!Restored.Mira.GardenRaidCount());
    PriorWard.Words.erase(PriorWard.Words.begin()+1,PriorWard.Words.begin()+71);
    PriorWard.Offset=0;PriorWard.Words[0]=34;
    Restored.Mira.Convoy[0].Pharmacy.Plot.Level=3;
    assert(Restored.Save(PriorWard)&&!Restored.Mira.GardenCount());
    assert(!Restored.Mira.Convoy[0].Pharmacy.Plot.Level&&Restored.Mira.HerbalistCount()==10);
    PriorWard.Words.erase(PriorWard.Words.begin()+1,PriorWard.Words.begin()+31);
    PriorWard.Offset=0;PriorWard.Words[0]=33;
    assert(Restored.Save(PriorWard)&&!Restored.Mira.HerbVengeanceCount());
    PriorWard.Words.erase(PriorWard.Words.begin()+1,PriorWard.Words.begin()+101);
    PriorWard.Offset=0;PriorWard.Words[0]=32;
    assert(Restored.Save(PriorWard)&&!Restored.Mira.HerbRescueCount());
    assert(Restored.Mira.Convoy[0].Pharmacy.Trail.Body.Health==100&&Restored.Mira.Convoy[0].Pharmacy.Trail.Harvest==1234);
    PriorWard.Words.erase(PriorWard.Words.begin()+1,PriorWard.Words.begin()+81);
    PriorWard.Offset=0;PriorWard.Words[0]=31;
    assert(Restored.Save(PriorWard)&&!Restored.Mira.HerbEscortCount()&&Restored.Mira.HerbalistCount()==10);
    assert(!Restored.Mira.Convoy[0].Pharmacy.Trail.Phase);
    PriorWard.Words.erase(PriorWard.Words.begin()+1,PriorWard.Words.begin()+61);
    PriorWard.Offset=0;PriorWard.Words[0]=30;
    assert(Restored.Save(PriorWard)&&!Restored.Mira.HerbalistCount());
    assert(Restored.Mira.Convoy[0].Pharmacy.Doses==2&&!Restored.Mira.Convoy[0].Pharmacy.Hired);
    PriorWard.Words.erase(PriorWard.Words.begin()+1,PriorWard.Words.begin()+21);
    PriorWard.Offset=0;PriorWard.Words[0]=29;
    assert(Restored.Save(PriorWard)&&!Restored.Mira.DeliveryCount()&&Restored.Mira.Convoy[0].TreatmentMs()==4000);
    assert(Victim.Site().X==-450&&Restored.Mira.VigilCount()==10);
    assert(Victim.Tick(60000)&&Victim.Vigil==5&&!Victim.Visit());
    DzWorld::Stream OldMedic;assert(Restored.Save(OldMedic));
    StripRegional(OldMedic); // v46
    OldMedic.Words.erase(OldMedic.Words.begin()+1,OldMedic.Words.begin()+41); // v45
    OldMedic.Words.erase(OldMedic.Words.begin()+1,OldMedic.Words.begin()+141); // v44
    OldMedic.Words.erase(OldMedic.Words.begin()+1,OldMedic.Words.begin()+61); // v43
    StripHarness(OldMedic); // v42
    OldMedic.Words.erase(OldMedic.Words.begin()+1,OldMedic.Words.begin()+51); // v41
    OldMedic.Words.erase(OldMedic.Words.begin()+1,OldMedic.Words.begin()+81); // v40
    OldMedic.Words.erase(OldMedic.Words.begin()+1,OldMedic.Words.begin()+61); // v39
    OldMedic.Words.erase(OldMedic.Words.begin()+1,OldMedic.Words.begin()+31); // v38
    OldMedic.Words.erase(OldMedic.Words.begin()+1,OldMedic.Words.begin()+51); // v37
    OldMedic.Words.erase(OldMedic.Words.begin()+1,OldMedic.Words.begin()+51);
    OldMedic.Words.erase(OldMedic.Words.begin()+1,OldMedic.Words.begin()+71);
    OldMedic.Words.erase(OldMedic.Words.begin()+1,OldMedic.Words.begin()+31);
    OldMedic.Words.erase(OldMedic.Words.begin()+1,OldMedic.Words.begin()+101);
    OldMedic.Words.erase(OldMedic.Words.begin()+1,OldMedic.Words.begin()+81);
    OldMedic.Words.erase(OldMedic.Words.begin()+1,OldMedic.Words.begin()+61);
    OldMedic.Words.erase(OldMedic.Words.begin()+1,OldMedic.Words.begin()+21);
    OldMedic.Words.erase(OldMedic.Words.begin()+1,OldMedic.Words.begin()+11);
    OldMedic.Words[0]=28;OldMedic.Reading=true;
    assert(Restored.Save(OldMedic)&&Victim.Vigil==1&&!Restored.Mira.VigilCount());
    StripRegional(FieldSave); // v46
    FieldSave.Words.erase(FieldSave.Words.begin()+1,FieldSave.Words.begin()+41); // v45
    FieldSave.Words.erase(FieldSave.Words.begin()+1,FieldSave.Words.begin()+141); // v44
    FieldSave.Words.erase(FieldSave.Words.begin()+1,FieldSave.Words.begin()+61); // v43
    StripHarness(FieldSave); // v42
    FieldSave.Words.erase(FieldSave.Words.begin()+1,FieldSave.Words.begin()+51); // v41
    FieldSave.Words.erase(FieldSave.Words.begin()+1,FieldSave.Words.begin()+81); // v40
    FieldSave.Words.erase(FieldSave.Words.begin()+1,FieldSave.Words.begin()+61); // v39
    FieldSave.Words.erase(FieldSave.Words.begin()+1,FieldSave.Words.begin()+31); // v38
    FieldSave.Words.erase(FieldSave.Words.begin()+1,FieldSave.Words.begin()+51); // v37
    FieldSave.Words.erase(FieldSave.Words.begin()+1,FieldSave.Words.begin()+51);
    FieldSave.Words.erase(FieldSave.Words.begin()+1,FieldSave.Words.begin()+71);
    FieldSave.Words.erase(FieldSave.Words.begin()+1,FieldSave.Words.begin()+31);
    FieldSave.Words.erase(FieldSave.Words.begin()+1,FieldSave.Words.begin()+101);
    FieldSave.Words.erase(FieldSave.Words.begin()+1,FieldSave.Words.begin()+81);
    FieldSave.Words.erase(FieldSave.Words.begin()+1,FieldSave.Words.begin()+61);
    FieldSave.Words.erase(FieldSave.Words.begin()+1,FieldSave.Words.begin()+21);
    FieldSave.Words.erase(FieldSave.Words.begin()+1,FieldSave.Words.begin()+11);
    FieldSave.Words.erase(FieldSave.Words.begin()+1,FieldSave.Words.begin()+101);
    FieldSave.Offset=0;FieldSave.Words[0]=27;
    assert(Restored.Save(FieldSave)&&Restored.Mira.MedicCount()==10&&!Restored.Mira.ProtectionCount());
    assert(Restored.Mira.Convoy[0].Medic.Load==4&&Restored.Mira.Convoy[0].Medic.Body.Health==100);
    StripRegional(Clinics); // v46
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+41); // v45
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+141); // v44
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+61); // v43
    StripHarness(Clinics); // v42
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+51); // v41
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+81); // v40
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+61); // v39
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+31); // v38
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+51); // v37
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+51);
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+71);
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+31);
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+101);
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+81);
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+61);
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+21);
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+11);
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+101);
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+51);
    Clinics.Offset=0;Clinics.Words[0]=26;
    assert(Restored.Save(Clinics)&&!Restored.Mira.MedicCount()&&Restored.Mira.Convoy[0].Medic.Load==-1);
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+21);
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+221);
    Clinics.Offset=0;Clinics.Words[0]=24;
    assert(Restored.Save(Clinics)&&!Restored.Mira.RescueCount()&&Restored.Mira.RecruitmentCount()==10);
    for(const auto& Family:Restored.Mira.Convoy)assert(Family.Post.Ready(2)&&!Family.Post.Crew[0].Weapon);
    Clinics.Words.erase(Clinics.Words.begin()+1,Clinics.Words.begin()+31);
    Clinics.Offset=0;Clinics.Words[0]=23;
    assert(Restored.Save(Clinics)&&!Restored.Mira.RecruitmentCount()&&Restored.Mira.DefendedCount()==10);
    for(const auto& Family:Restored.Mira.Convoy)assert(!Family.Post.Guards&&!Family.Post.Drill&&Family.Post.Fort==3);
    StripRegional(Archive); // v46
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+41); // v45
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+141); // v44
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+61); // v43
    StripHarness(Archive); // v42
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+51); // v41
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+81); // v40
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+61); // v39
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+31); // v38
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+51); // v37
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+51);
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+71);
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+31);
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+101);
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+81);
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+61);
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+21);
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+11);
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+101);
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+51);
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+21);
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+221);
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+31);
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+71);
    Archive.Offset=0;Archive.Words[0]=22;
    assert(Restored.Save(Archive)&&!Restored.Mira.DefendedCount()&&!Restored.Mira.Convoy[0].Post.Active());
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+32);
    Archive.Offset=0;Archive.Words[0]=21;
    assert(Restored.Save(Archive)&&!Restored.Mira.Stretcher&&!Restored.Mira.RestoredCount());
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+33);
    Archive.Offset=0;Archive.Words[0]=20;
    assert(Restored.Save(Archive)&&!Restored.Mira.VowsDone()&&!Restored.Mira.Potions&&!Restored.Mira.Bandages);
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+61);
    Archive.Offset=0;Archive.Words[0]=19;
    assert(Restored.Save(Archive)&&Restored.Mira.Convoy[0].Dressing==1&&!Restored.Mira.Convoy[0].Lost());
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+81);
    Archive.Offset=0;Archive.Words[0]=18;
    assert(Restored.Save(Archive,true)&&Restored.Mira.GuardCount()==0&&Restored.Mira.Verdict==1);
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+11);
    Archive.Offset=0;Archive.Words[0]=17;
    assert(Restored.Save(Archive,true)&&Restored.Mira.RoadMs[9]==0&&Restored.Mira.Verdict==1);
    Archive.Words.erase(Archive.Words.begin()+1,Archive.Words.begin()+32);
    Archive.Offset=0;Archive.Words[0]=16;
    assert(Restored.Save(Archive,true)&&Restored.Mira.Verdict==1&&!Restored.Mira.AfterCount());
    {
        DzWorld::Snapshot Native;
        Native.Story.Begin();Native.Story.Learned[SurvivalEquipment::HarnessRecipe]=true;
        DzWorld::Stream Equipment;assert(Native.Save(Equipment)&&Equipment.Words[0]==16);
        Equipment.Reading=true;
        DzWorld::Snapshot Returned;
        assert(Returned.Save(Equipment)&&!Returned.WithMira&&Returned.Story.Learned[SurvivalEquipment::HarnessRecipe]);
        Native.Gear.Fabric=3;Native.Gear.Trim=2;
        for(int Version:{17,18,46}){
            Native.Gear.ArmourCut=Version==17?0:1;Native.WithMira=Version==46;
            DzWorld::Stream Regional;assert(Native.Save(Regional)&&Regional.Words[0]==Version);
            Regional.Reading=true;
            assert(Returned.Save(Regional)&&Returned.WithMira==Native.WithMira);
            assert(Returned.Gear.Fabric==3&&Returned.Gear.Trim==2&&Returned.Gear.ArmourCut==Native.Gear.ArmourCut);
        }
    }
    // Build an old campaign fixture using the original v10 body and the v15 story.
    DzWorld::Stream OldBody,OldStory;
    A.WithMira=false;
    assert(A.Save(OldBody)&&OldBody.Words[0]==10);
    A.Mira.Save(OldStory,15);
    OldBody.Words.insert(OldBody.Words.begin()+1,OldStory.Words.begin(),OldStory.Words.end());
    Data=OldBody;Data.Reading=true;
    Data.Words[0]=15;Data.Offset=0;
    assert(B.Save(Data,true)&&B.Mira.AshCount()==0&&B.Mira.Debt[4].Step==4);

    for(int K=0;K<10;++K){
        auto& D=Cases.Debt[K];
        for(int Step=0;Step<=6;++Step){
            D.Step=Step;
            const int Expected[]={0,0,1,2,2,3,3};
            assert(D.Count()==Expected[Step]);
        }
    }
    assert(Cases.DebtCount()==30);
    auto& Knock=Cases.Debt[0];
    assert(!Knock.Beat(0,1)&&Knock.Progress==0);
    assert(!Knock.Beat(0,0)&&!Knock.Beat(0,0)&&Knock.Beat(0,1));
    assert(!Knock.Beat(7,1)&&!Knock.Beat(7,0)&&Knock.Beat(7,1));
    Cases.Debt[3].Step=1;Cases.Debt[3].Floor=53;
    Cases.DebtKill(3,52);assert(Cases.Debt[3].Progress==0);
    Cases.DebtKill(3,53);assert(Cases.Debt[3].Progress==1);
    Cases.Debt[5].Step=1;Cases.Debt[5].Progress=2;
    Cases.DebtKill(4,20);assert(Cases.Debt[5].Progress==2);
    Cases.DebtKill(5,20);assert(Cases.Debt[5].Progress==0);
    for(int K=9;K>=0;--K)Data.Words.erase(Data.Words.begin()+1+10*K,Data.Words.begin()+5+10*K);
    Data.Words[0]=14;Data.Offset=0;assert(B.Save(Data,true)&&B.Mira.DebtCount()==0&&B.Mira.Oath[1]==1);
    B.Mira.OathKill(3,7);assert(!B.Mira.Defeated[3]);B.Mira.OathKill(3,8);assert(B.Mira.Defeated[3]==1);
    for(int K=9;K>=0;--K)Data.Words.erase(Data.Words.begin()+1+6*K,Data.Words.begin()+5+6*K);
    Data.Words[0]=13;Data.Offset=0;assert(B.Save(Data,true)&&B.Mira.Oath[1]==0&&B.Mira.Trace[1]==1);
    Data.Words.erase(Data.Words.begin()+1,Data.Words.begin()+21);Data.Words[0]=12;
    Data.Offset=0;assert(B.Save(Data,true)&&B.Mira.Trace[1]==0&&B.Mira.Trophies[1]==2);
    Data.Offset=0;Data.Words[1]=3;assert(!B.Save(Data,true));
}
