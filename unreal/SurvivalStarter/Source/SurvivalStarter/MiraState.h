#pragma once
#include "MiraEscort.h"
#include "MiraGreatHunt.h"
struct FMiraDebt {
    // 0 rumour, 1 investigation, 2 decision, 3/4 cave or seal, 5/6 remembered ending.
    int Step=0,Progress=0,Timer=0,Floor=0;
    int Count()const{return Step>=5?3:Step>=3?2:Step==2?1:0;}
    bool Beat(int K,int Strong){
        const int Pattern=K==0?1:5; // weak weak strong or strong weak strong
        if(Progress>2||Strong!=((Pattern>>(2-Progress))&1)){Progress=0;return false;}
        if(++Progress==3){Progress=0;return true;}
        return false;
    }
};
struct FMiraAsh {
    // 0 dormant, 1 investigation, 2 witness, 3 archive, 4 public, 5 sealed.
    int Step=0,Shelter=0,Kill=0,Floor=0;
    int Count()const{return Step>=4?3:Step>=2?Step-1:0;}
    bool Safe()const{return Step>=4&&Shelter==1;}
};
struct FMiraAfter {
    // 0 offer, 1 investigation, 2 choice, 3 rescue, 4 warrant, 5 refuge, 6 seized.
    int Step=0,Floor=0,Kills=0;
    int Count()const{return Step>=5?3:Step>=3?2:Step==2?1:0;}
};
struct FMiraState {
    FMiraGreatHunt Great[10]{};
    // Count trophies only after the player has collected the payment.
    int GreatCount()const{
        int Sum=0;
        for(const auto& Hunt:Great)for(int Status:Hunt.Stage)Sum+=int(Status==3);
        return Sum;
    }
    FMiraAfter After[10]{};
    int LegacyEnd=0;
    int RoadMs[10]{};
    MiraRoad::Journey Convoy[10]{};
    int Bandages=0,Potions=0,Stretcher=0;
    bool MakeStretcher(){
        if(Stretcher||Made[3]<2||Bandages<2)return false;
        Made[3]-=2;Bandages-=2;Stretcher=1;return true;
    }
    bool BuildClinic(int K){
        if(Convoy[K].Clinic||Made[3]<3||Made[7]<2||Bandages<2)return false;
        Made[3]-=3;Made[7]-=2;Bandages-=2;Convoy[K].Clinic=1;Convoy[K].Pharmacy.Doses=2;return true;
    }
    // Each biome awards its herbalist contract once.
    // A repeat outing restocks the ward without paying the contract twice.
    // A garden contract is paid once per biome, regardless of later harvests.
    // Paid disorientation contracts are independent of lure upgrades.
    int ConfusionCount()const{
        int Sum=0;
        for(const auto& J:Convoy)Sum+=int(J.Pharmacy.Plot.ConfuseJob==2);
        return Sum;
    }
    // Count claimed deception contracts independently from basic lure jobs.
    int TrickCount()const{
        int Sum=0;
        for(const auto& J:Convoy)Sum+=int(J.Pharmacy.Plot.TrickJob==2);
        return Sum;
    }
    // Count each paid lure contract once.
    int LureCount()const{
        int Sum=0;
        for(const auto& J:Convoy)Sum+=int(J.Pharmacy.Plot.LureJob==2);
        return Sum;
    }
    // Only collected camouflage contracts count toward the journal total.
    int MaskCount()const{
        int Sum=0;
        for(const auto& J:Convoy)Sum+=int(J.Pharmacy.Plot.MaskJob==2);
        return Sum;
    }
    // Count paid production quests, independent of the currently mounted module.
    int WorkshopCount()const{
        int Sum=0;
        for(const auto& J:Convoy)Sum+=J.Pharmacy.Plot.WorkshopPaid;
        return Sum;
    }
    // One expansion reward per settlement.
    int UpgradeCount()const{
        int Sum=0;
        for(const auto& J:Convoy)Sum+=J.Pharmacy.Plot.UpgradePaid;
        return Sum;
    }
    // Completed security contracts across the ten settlements.
    int SecurityCount()const{
        int Sum=0;
        for(const auto& J:Convoy)Sum+=int(J.Pharmacy.Plot.Secured==2);
        return Sum;
    }
    int GardenRaidCount()const{
        int Sum=0;
        for(const auto& J:Convoy){
            const auto& P=J.Pharmacy.Plot;
            Sum+=int(P.Defense==2)+int(P.Rebuild==2);
        }
        return Sum;
    }
    int GardenCount()const{int Sum=0;for(const auto& J:Convoy)Sum+=J.Pharmacy.Plot.Paid;return Sum;}
    int HerbVengeanceCount()const{int Sum=0;for(const auto& J:Convoy)Sum+=J.Pharmacy.Trail.Vengeance==5;return Sum;}
    int HerbRescueCount()const{int Sum=0;for(const auto& J:Convoy)Sum+=J.Pharmacy.Trail.Rescue==2;return Sum;}
    int HerbEscortCount()const{int Sum=0;for(const auto& J:Convoy)Sum+=J.Pharmacy.Trail.Task==2;return Sum;}
    int HerbalistCount()const{int Sum=0;for(const auto& J:Convoy)Sum+=J.Pharmacy.Paid;return Sum;}
    int DeliveryCount()const{int Sum=0;for(const auto& J:Convoy)Sum+=J.Delivery==2;return Sum;}
    int VigilCount()const{int Sum=0;for(const auto& J:Convoy)Sum+=J.Medic.Vigil==5;return Sum;}
    int ProtectionCount()const{int Sum=0;for(const auto& J:Convoy)Sum+=J.Medic.Protection==2;return Sum;}
    int MedicCount()const{int Sum=0;for(const auto& J:Convoy)Sum+=J.Medic.Job==3;return Sum;}
    int GuardRevengeCount()const{int Sum=0;for(const auto& J:Convoy)Sum+=J.Post.Revenge==4;return Sum;}
    // Check the shared litter before detaching either NPC. Preserve wound and dressing.
    bool LiftHerbalist(int K){
        if(K<0||K>=10||!Stretcher||Carrying())return false;
        auto& J=Convoy[K];
        auto& T=J.Pharmacy.Trail;
        if(!T.Body.Bleed)return false;
        if(J.Medic.Load==6){J.Medic.Load=-1;J.Medic.Half=J.Medic.Covered=0;}
        T.Carrier=-1;T.Hero=true;return true;
    }
    bool Carrying()const{for(const auto& J:Convoy)if(J.Pharmacy.Trail.Hero||J.Medic.Evacuating||J.Carried>=0||J.Post.Evac>=0)return true;return false;}
    int RescueCount()const{int Sum=0;for(const auto& J:Convoy)Sum+=J.Post.Rescue==2;return Sum;}
    int RecruitmentCount()const{int Sum=0;for(const auto& J:Convoy)Sum+=J.Post.Enlist==3;return Sum;}
    int DefendedCount()const{int Sum=0;for(const auto& J:Convoy)Sum+=J.Post.Contract==2;return Sum;}
    int RestoredCount()const{int Sum=0;for(const auto& J:Convoy)Sum+=J.Repair==3;return Sum;}
    bool Rebuild(int K,int* StockRow){
        auto& J=Convoy[K];
        if(!J.Lost()||J.Moving()||J.Repair==3)return false;
        if(!J.Repair){J.Repair=1;return true;}
        if(J.Repair==1){
            if(!J.Clinic||StockRow[K%2]<2)return false;
            StockRow[K%2]-=2;J.Repair=2;return true;
        }
        if(Made[3]<J.Lost()||Made[7]<1)return false;
        Made[3]-=J.Lost();--Made[7];J.Repair=3;return true;
    }
    bool Produce(int* Row,bool Potion){
        int& Qty=Potion?Potions:Bandages;
        const int A=Potion?1:2,B=Potion?2:0;
        if(Qty>=99||Row[0]<A||Row[1]<B)return false;
        Row[0]-=A;Row[1]-=B;++Qty;return true;
    }
    bool Heal(int K,int& Raw,bool Potion){
        auto& J=Convoy[K];
        const int I=J.Urgent();
        if(I<0)return false;
        if(Potion){
            if(!Potions)return false;
            --Potions;J.Carried=-1;J.Bleed[I]=0;J.Exposure=-8000;
            for(int& B:J.Bleed)if(B>0)B=45000;
            return true;
        }
        if(!J.Dressing&&Bandages)return J.Treat(Bandages);
        return J.Treat(Raw);
    }
    int VowsDone()const{int Sum=0;for(const auto& J:Convoy)Sum+=J.Vow==3;return Sum;}
    int GuardCount()const{int Sum=0;for(const auto& J:Convoy)Sum+=J.Done();return Sum;}
    int Havens()const{int N=0;for(int K=0;K<10;++K)N+=After[K].Step==5&&Convoy[K].Lost()<3;return N;}
    int AfterClosed()const{int N=0;for(const auto& D:After)N+=D.Step>=5;return N;}
    int AfterCount()const{int N=LegacyEnd!=0;for(const auto& D:After)N+=D.Count();return N;}
    int HeroEnding(int Office)const{
        if(!Verdict||LegacyEnd||AfterClosed()!=10)return 0;
        return (Office?3:1)+int(Havens()<6);
    }
    int RescuePrice(int K)const{
        return 2+int(Verdict==1||Verdict==4)-int(Ash[K].Safe())-int(Oath[K]==5);
    }
    int FoodPrice()const{
        if(LegacyEnd>=3)return 5;
        if(LegacyEnd==1)return 1;
        return 5-(Havens()+2)/3;
    }
    int Bounty()const{
        if(LegacyEnd==1||LegacyEnd==2)return 0;
        int Paid=0;
        for(int K=0;K<10;++K)Paid+=After[K].Step==6&&Convoy[K].Lost()<3;
        return Paid+(LegacyEnd>=3?5:0);
    }
    void AfterKill(int K,int Level){
        if(K<0||K>=10||Ash[K].Step!=4)return;
        auto& D=After[K];
        if(D.Step==3&&Level>=D.Floor&&D.Kills<(Ash[K].Safe()?1:2))++D.Kills;
    }
    FMiraAsh Ash[10]{};
    int Verdict=0;
    int AshClosed()const{int N=0;for(const auto& A:Ash)N+=A.Step>=4;return N;}
    int AshSafe()const{int N=0;for(const auto& A:Ash)N+=A.Safe();return N;}
    int AshPublic()const{int N=0;for(const auto& A:Ash)N+=A.Step==4;return N;}
    int AshCount()const{int N=Verdict!=0;for(const auto& A:Ash)N+=A.Count();return N;}
    int AshPrice(int K,int From)const{return 2-int(Oath[K]==5)-int(Ash[From].Safe());}
    int AshEnding(int Burn)const{
        if(Verdict||AshClosed()!=10)return 0;
        const int Base=Burn?3:AshPublic()>=6?1:5;
        return Base+int(AshSafe()<5);
    }
    void AshKill(int K,int Level){
        if(K>=0&&K<10&&Ash[K].Step==1&&Level>=Ash[K].Floor)Ash[K].Kill=1;
    }
    FMiraDebt Debt[10]{};
    int DebtCount()const{int Sum=0;for(const auto& D:Debt)Sum+=D.Count();return Sum;}
    void DebtKill(int K,int Level){
        if(K==3&&Debt[3].Step==1&&Level>=Debt[3].Floor)Debt[3].Progress=1;
        if(K==5&&Debt[5].Step==1)Debt[5].Progress=0;
    }
    // 0 ready, 1 trial, 2 riddle, 3 relief, 4 verdict, 5 alliance, 6 payout.
    int Oath[10]{}, Seconds[10]{}, Defeated[10]{}, Threshold[10]{};
    int Allies() const {int N=0;for(int V:Oath)N+=V==5;return N;}
    int Completed() const {int N=0;for(int V:Oath)N+=V>=5?4:V>1?V-1:0;return N;}
    void OathKill(int K,int Level){
        if(K>=0&&K<10&&Oath[K]==3&&Level>=Threshold[K]&&Defeated[K]<2)++Defeated[K];
    }
    // 0 offer, 1-2 tracks, 3 report, 4 craft offer, 5 crafting, 6 trophy offer, 7 hunting, 8 done.
    int Trace[10]{}, Demand[10]{};
    int Contract[10]{}, Trophies[10]{}, Required[10]{}, MinEnemy[10]{};
    int Prologue=0, World=0, XP=0, Gold=0, Watch=0, Post=0, Filter=0, Shield=0, Dust=0, Time=0, Hunt=0, Rain=0;
    int Stage[7]{}, SideDone[7]{}, Local[35]{}, Race[7]{}, Cache[7]{}, Route[6]{}, Stock[8]{}, Power[4]{}, Item[4]{}, Grade[4]{};
    int Made[8]{}, Harvested[56]{}, Regrow[56]{}, Accepted[35]{};
    template<class Stream> void Save(Stream& S,int Version){
        for(auto& Hunt:Great){
            if(Version>=45)Hunt.Save(S);
            else if(S.Reading)Hunt={};
        }
        for(auto& J:Convoy){
            if(Version>=44)J.Pharmacy.Plot.SavePatterns(S);
            else if(S.Reading)J.Pharmacy.Plot={};
        }
        for(auto& J:Convoy){
            if(Version>=43)J.Pharmacy.Plot.SaveTrick(S);
        }
        for(auto& J:Convoy){
            if(Version>=41)J.Pharmacy.Plot.SaveLure(S);
        }
        for(auto& J:Convoy){
            if(Version>=40)J.Pharmacy.Plot.SaveMask(S);
        }
        for(auto& J:Convoy){
            if(Version>=39)J.Pharmacy.Plot.SaveModules(S);
        }
        for(auto& J:Convoy){
            if(Version>=38)J.Pharmacy.Plot.SaveRanks(S);
        }
        for(auto& J:Convoy){
            if(Version>=37)J.Pharmacy.Plot.SaveWorks(S);
        }
        for(auto& J:Convoy){
            if(Version>=36)J.Pharmacy.Plot.SaveRaid(S);
        }
        for(auto& J:Convoy){
            if(Version>=35)J.Pharmacy.Plot.Save(S);
            else if(S.Reading)J.Pharmacy.Plot={};
        }
        if(Version>=34)for(auto& J:Convoy)J.Pharmacy.Trail.SaveGrave(S);
        for(auto& J:Convoy){
            if(Version>=33)J.Pharmacy.Trail.SaveWound(S);
            else if(S.Reading)J.Pharmacy.Trail={};
        }
        for(auto& J:Convoy){
            if(Version>=32)J.Pharmacy.Trail.Save(S);
            else if(S.Reading)J.Pharmacy.Trail={};
            if(S.Reading&&Version==33){
                auto& T=J.Pharmacy.Trail;
                T.Vengeance=T.GraveX=T.GraveY=0;
                if(T.Body.Dead())T.MarkLoss();
            }
        }
        if(Version>=31)for(auto& J:Convoy)J.Pharmacy.Save(S);
        for(auto& J:Convoy){
            if(Version>=30){S.Field(J.Expansion,0,2);S.Field(J.Delivery,0,2);}
            else if(S.Reading)J.Expansion=J.Delivery=0;
        }
        for(auto& J:Convoy){
            auto& M=J.Medic;
            // Restore at the last safe ground point, as with guards.
            if(S.Reading){M.Carrier=-1;M.Evacuating=false;M.CarryHalf=M.Vigil=0;}
            if(Version>=29)S.Field(M.Vigil,0,5);
        }
        for(auto& J:Convoy){
            if(Version>=28)J.Medic.SaveCover(S);
            else if(S.Reading)J.Medic={};
        }
        for(auto& J:Convoy){
            if(Version>=27)J.Medic.Save(S);
            if(S.Reading&&Version==28&&J.Medic.Body.Dead())J.Medic.Vigil=1;
        }
        for(auto& J:Convoy){
            if(S.Reading){J.Post.Evac=-1;J.Post.CarryHalf=J.Post.Fallen=J.Post.Revenge=0;}
            if(Version>=26){S.Field(J.Post.Fallen,0,7);S.Field(J.Post.Revenge,0,4);}
        }
        for(auto& J:Convoy){
            if(Version>=25)J.Post.SaveCrew(S);
            else if(S.Reading){J.Post.Rescue=0;for(auto& D:J.Post.Crew)D={};}
        }
        for(auto& J:Convoy){
            auto& Unit=J.Post;
            if(Version>=24){S.Field(Unit.Guards,0,2);S.Field(Unit.Drill,0,3);S.Field(Unit.Enlist,0,3);}
            else if(S.Reading)Unit.Guards=Unit.Drill=Unit.Enlist=0;
        }
        for(auto& J:Convoy){
            if(Version>=23)J.Post.Save(S);
            else if(S.Reading)J.Post={};
            if(S.Reading)J.Post.Remember();
        }
        for(auto& J:Convoy){
            if(S.Reading)J.Clinic=J.Repair=J.RestMs=J.HalfTick=0;
            if(Version>=22){S.Field(J.Clinic,0,1);S.Field(J.Repair,0,3);S.Field(J.RestMs,0,4000);}
            if(S.Reading&&Version<31){J.Pharmacy={};J.Pharmacy.Doses=J.Clinic?2:0;}
        }
        if(Version>=22)S.Field(Stretcher,0,1);
        else if(S.Reading)Stretcher=0;
        for(auto& J:Convoy){
            if(S.Reading){J.Carried=-1;J.Vow=J.Slain=J.Quota=0;}
            if(Version>=21){S.Field(J.Vow,0,3);S.Field(J.Slain,0,3);S.Field(J.Quota,0,3);}
        }
        if(Version>=21){S.Field(Bandages,0,99);S.Field(Potions,0,99);}
        else if(S.Reading)Bandages=Potions=0;
        for(auto& J:Convoy){
            if(Version>=20)J.SaveRisk(S);
            else if(S.Reading)J=MiraRoad::Journey{};
        }
        for(auto& J:Convoy){
            if(Version>=19)J.Save(S);
            else J=MiraRoad::Journey{};
        }
        for(int& Ms:RoadMs){
            if(Version>=18)S.Field(Ms,0,16800);
            else Ms=0;
        }
        if(Version>=17){
            S.Field(LegacyEnd,0,4);
            for(auto& D:After){
                S.Field(D.Step,0,6);S.Field(D.Floor,0,60);S.Field(D.Kills,0,2);
            }
        }else{
            LegacyEnd=0;for(auto& D:After)D=FMiraAfter{};
        }
        if(Version>=16){
            S.Field(Verdict,0,6);
            for(auto& A:Ash){
                S.Field(A.Step,0,5);S.Field(A.Shelter,0,1);S.Field(A.Kill,0,1);S.Field(A.Floor,0,60);
            }
        }else{
            Verdict=0;for(auto& A:Ash)A=FMiraAsh{};
        }
        for(int I=0;I<10;++I){
            auto& D=Debt[I];
            if(Version>=15){
                S.Field(D.Step,0,6);S.Field(D.Progress,0,I==2?5:I==5||I==7||I==0?2:1);
                S.Field(D.Timer,0,35);S.Field(D.Floor,0,60);
            }else D=FMiraDebt{};
            if(Version>=14){
                S.Field(Oath[I],0,6);S.Field(Seconds[I],0,60);S.Field(Defeated[I],0,2);S.Field(Threshold[I],0,60);
            }else Oath[I]=Seconds[I]=Defeated[I]=Threshold[I]=0;
            if(Version>=13){S.Field(Trace[I],0,8);S.Field(Demand[I],0,3);}
            else {Trace[I]=0;Demand[I]=0;}
        }
        if(Version>=12)for(int I=0;I<10;I++){
            S.Field(Contract[I],0,2);S.Field(Trophies[I],0,3);S.Field(Required[I],0,3);S.Field(MinEnemy[I],0,60);
        }
        if(Version>=11){
            for(int& V:Made) S.Field(V,0,99);
            for(int& V:Harvested) S.Field(V,0,8);
            for(int& V:Regrow) S.Field(V,0,90);
            for(int& V:Accepted) S.Field(V,0,1);
        }
        S.Field(Prologue,0,14); S.Field(World,0,6); S.Field(XP,0,20000); S.Field(Gold,0,10000000);
        for(auto* V:{&Watch,&Post,&Filter}) S.Field(*V,0,1);
        for(auto* V:{&Shield,&Dust,&Time,&Hunt,&Rain}) S.Field(*V,0,200000);
        for(int I=0;I<7;++I){
            S.Field(Stage[I],0,I==1||I==2?4:10);
            S.Field(SideDone[I],0,I==6?0:I==3||I==4?3:1);
            S.Field(Race[I],0,200000000); S.Field(Cache[I],0,1);
        }
        for(int& V:Local) S.Field(V,0,2);
        for(int& V:Route) S.Field(V,0,3);
        for(int& V:Stock) S.Field(V,0,999);
        for(int I=0;I<4;++I){
            S.Field(Power[I],0,1000); S.Field(Item[I],0,I?2:3); S.Field(Grade[I],0,3);
        }
    }
};
