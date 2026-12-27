#pragma once
#include "MiraRoad.h"
#include <cmath>

namespace MiraRoad {
struct XY { double X=0,Y=0; };
inline double Gap(XY A,XY B){return std::hypot(A.X-B.X,A.Y-B.Y);}
inline XY Stop(int DirectionSign,int I){
    return {double(Span*DirectionSign+(I-1)*122),double((I-1)*82-34)};
}
inline bool InLane(XY A){return std::abs(A.X)<=1920&&A.Y>=-490&&A.Y<=125;}
inline double SegmentGap(XY A,XY B,XY P){
    const double X=B.X-A.X,Y=B.Y-A.Y;
    const double T=std::clamp(((P.X-A.X)*X+(P.Y-A.Y)*Y)/std::max(.001,X*X+Y*Y),0.,1.);
    return Gap({A.X+T*X,A.Y+T*Y},P);
}
// Search from the actual position. A fresh sweep checks every edge, including the last partial step.
template<class Passable> XY Detour(XY Start,XY Goal,Passable Clear,bool Field=false){
    if(Clear(Start,Goal))return Goal;
    // A blocked endpoint cannot be reached by any detour. Retry when it clears.
    if(!Clear(Goal,Goal))return Start;
    constexpr int W=65,H=21,N=W*H,Mid=N/2;
    int Queue[N],First[N]{};
    int Head=0,Tail=1;
    Queue[0]=Mid;First[Mid]=Mid;
    auto Cell=[&](int Id){return XY{Start.X+(Id%W-W/2)*62.,Start.Y+(Id/W-H/2)*62.};};
    const int Sign=Goal.X>=Start.X?1:-1;
    // Cache blocked cells for this query only. Dynamic obstacles may move between queries.
    bool Blocked[N]{};
    while(Head<Tail){
        const int U=Queue[Head++];
        const XY A=Cell(U);
        if(U!=Mid&&(Field||Gap(A,Goal)<95.)&&Clear(A,Goal))return Cell(First[U]);
        for(int Move:{Sign,-W,W,-Sign}){
            const int V=U+Move;
            if(V<0||V>=N||First[V]||Blocked[V]||std::abs(V%W-U%W)>1)continue;
            const XY B=Cell(V);
            if(!Field&&!InLane(B)){Blocked[V]=true;continue;}
            if(!Clear(A,B)){Blocked[V]=!Clear(B,B);continue;}
            Queue[Tail++]=V;First[V]=U==Mid?V:First[U];
        }
    }
    return Start;
}
constexpr XY Infirmary{825,120};
struct Defender {
    // At zero health a positive bleed timer means a rescue is still possible.
    int Health=100,Bleed=0,Weapon=0,Armour=0,Rest=0,X=0,Y=0;
    bool Dead()const{return Health==0&&Bleed==0;}
    bool Tick(int Delta){
        if(Delta<=0)return false;
        Rest=std::max(0,Rest-Delta);
        if(!Bleed)return false;
        Bleed=std::max(0,Bleed-Delta);
        if(!Bleed){Weapon=Armour=0;return true;}
        return false;
    }
    bool Hurt(int Damage,int Dx,int Dy){
        if(Health<=0||Rest>0||Damage<=0)return false;
        Health=std::max(0,Health-std::max(1,Damage*(100-25*Armour)/100));
        Rest=2200;
        if(Health)return false;
        X=std::clamp(Dx,-4200,4200);Y=std::clamp(Dy,-4200,4200);
        Bleed=60000;return true;
    }
    bool Fit(bool Plate,int& Iron,int& Wire){
        int& Tier=Plate?Armour:Weapon;
        const int Bars=Tier+(Plate?2:1);
        if(!Health||Tier>=2||Iron<Bars||Wire<1)return false;
        Iron-=Bars;--Wire;++Tier;return true;
    }
    template<class Archive> void Save(Archive& S){
        S.Field(Health,0,100);S.Field(Bleed,0,60000);
        S.Field(Weapon,0,2);S.Field(Armour,0,2);S.Field(Rest,0,8000);
        S.Field(X,-4200,4200);S.Field(Y,-4200,4200);
    }
};
struct Outpost {
    Defender Crew[3]{};
    int Rescue=0;
    // Fallen records posts, not the current occupants. Revenge 1..3 is a two-point hunt.
    int Fallen=0,Revenge=0,Evac=-1,CarryHalf=0;
    void Remember(){
        for(int I=0;I<3;++I)if(Posted(I)&&Crew[I].Dead())Fallen|=1<<I;
    }
    int Memorial()const{return Fallen&1?0:Fallen&2?1:2;}
    bool Pledge(){
        if(!Fallen||Revenge)return false;
        Revenge=1;return true;
    }
    void Hunt(bool Night){
        if(Revenge==1||Revenge==2)Revenge=std::min(3,Revenge+(Night?2:1));
    }
    bool Settle(){
        if(Revenge!=3)return false;
        Revenge=4;return true;
    }
    bool LiftGuard(int Skip=-1){
        if(Evac>=0||Patient(Skip)<0)return false;
        Evac=Patient(Skip);CarryHalf=0;return true;
    }
    bool TickGuard(int I,int Delta){
        if(!Posted(I))return false;
        if(I==Evac){
            const int Total=Delta+CarryHalf;
            CarryHalf=Total%2;Delta=Total/2;
        }
        if(!Crew[I].Tick(Delta))return false;
        Fallen|=1<<I;
        if(Evac==I)Evac=-1;
        return true;
    }
    void Restore(int I){
        auto& D=Crew[I];
        if(D.Bleed&&!Rescue)Rescue=1;
        if(Evac==I)Evac=-1;
        D.Health=100;D.Bleed=0;D.Rest=8000;
    }
    int AttendGuard(XY Ward,int& Cooldown,int Delta){
        if(Delta<=0)return -1;
        Cooldown=std::max(0,Cooldown-Delta);
        if(Cooldown)return -1;
        int Chosen=-1;
        for(int I=0;I<3;++I){
            const auto& D=Crew[I];
            if(!Posted(I)||!D.Bleed||Gap({double(D.X),double(D.Y)},Ward)>365.)continue;
            if(Chosen<0||D.Bleed<Crew[Chosen].Bleed)Chosen=I;
        }
        if(Chosen>=0){Restore(Chosen);Cooldown=4000;}
        return Chosen;
    }
    bool Posted(int I)const{return I==2?Fort==3:I>=0&&I<Guards;}
    bool Ready(int I)const{return Posted(I)&&Crew[I].Health>0;}
    int Living()const{return int(Posted(0)&&!Crew[0].Dead())+int(Posted(1)&&!Crew[1].Dead());}
    bool BowmanNeeded()const{return Posted(2)&&Crew[2].Dead();}
    int Patient(int Skip=-1)const{
        if(Evac>=0&&Crew[Evac].Bleed>0)return Evac;
        int Id=-1;
        for(int I=0;I<3;++I)if(I!=Skip&&Posted(I)&&Crew[I].Bleed>0&&(Id<0||Crew[I].Bleed<Crew[Id].Bleed))Id=I;
        return Id;
    }
    bool Help(int I,int& Bandages,int& Potions){
        if(!Posted(I)||Crew[I].Dead()||Crew[I].Health>=100)return false;
        auto& D=Crew[I];
        if(Bandages>0)--Bandages;
        else if(Potions>0)--Potions;
        else return false;
        Restore(I);return true;
    }
    bool PayRescue(){
        if(Rescue!=1)return false;
        Rescue=2;return true;
    }
    int Appearance()const{
        int Code=0;
        for(const auto& D:Crew)Code=Code*12+(D.Dead()?11:D.Bleed?10:D.Weapon+3*D.Armour);
        return Code;
    }
    template<class Archive> void SaveCrew(Archive& S){
        S.Field(Rescue,0,2);for(auto& D:Crew)D.Save(S);
    }
    int Guards=0,Drill=0,Enlist=0;
    int HirePrice()const{return BowmanNeeded()?20:12+Living()*8;}
    int DrillPrice()const{return 10+Drill*10;}
    bool Hire(int& Coins,int& Meals){
        if(Active()||Breach||(!BowmanNeeded()&&Living()>=2)||Coins<HirePrice()||Meals<1)return false;
        Remember();
        Coins-=HirePrice();--Meals;
        if(BowmanNeeded()){Crew[2]={};return true;}
        int Slot=0;while(Slot<Guards&&!Crew[Slot].Dead())++Slot;
        Crew[Slot]={};if(Slot==Guards)++Guards;
        if(!Enlist)Enlist=1;
        return true;
    }
    bool Train(int& Coins,int& Supplies){
        if(Active()||Breach||!Living()||Drill>=3||Coins<DrillPrice()||Supplies<Drill+1)return false;
        Coins-=DrillPrice();Supplies-=Drill+1;++Drill;
        return true;
    }
    bool Prove(){
        if(Enlist!=1||!Living()||!Drill)return false;
        Enlist=2;return true;
    }
    bool PayRecruit(){
        if(Enlist!=2)return false;
        Enlist=3;return true;
    }
    int Delay(bool Bow)const{return Bow?2700-Drill*350:1950-Drill*250;}
    int Power(bool Bow)const{return (Bow?16:12)+Drill*6;}
    // Fort: home, storehouse, stockade, watchtower. Contract: open, won, paid.
    int Fort=0,Contract=0,Night=0,Repelled=0,Strength=0,Warning=0,Breach=0;
    static int Date(int Year,int Day,float Hour){
        return (Year-1)*40+Day+1-int(Hour<6.f);
    }
    int Capacity()const{return (Fort==3?90:Fort==2?75:Fort==1?45:30)*1000;}
    bool Active()const{return Night>0&&Repelled<2&&Strength>0&&!Breach;}
    void Dawn(){Strength=Warning=0;}
    bool Start(int DateId){
        if(DateId<=0||Night==DateId||Breach)return false;
        Night=DateId;Repelled=Ready(2)?1:0;Strength=Capacity();Warning=Ready(2)?9000:3000;
        return true;
    }
    bool Hit(int Delta){
        if(!Active()||Delta<=0)return false;
        Strength=std::max(0,Strength-Delta);
        if(Strength)return false;
        Breach=1;Warning=0;return true;
    }
    bool Kill(){
        if(!Active()||Warning)return false;
        if(++Repelled<2){Warning=3000;return true;}
        if(!Contract)Contract=1;
        return true;
    }
    bool Claim(){
        if(Contract!=1)return false;
        Contract=2;return true;
    }
    int Beams()const{return Breach?1:Fort==0?2:Fort==1?4:3;}
    int Stone()const{return Breach?0:Fort==2?3:1;}
    bool Build(int& Wood,int& Rock){
        if(Active()||(!Breach&&Fort>=3)||Wood<Beams()||Rock<Stone())return false;
        Wood-=Beams();Rock-=Stone();
        if(Breach)Breach=0;else ++Fort;
        return true;
    }
    template<class Archive> void Save(Archive& S){
        S.Field(Fort,0,3);S.Field(Contract,0,2);S.Field(Night,0,1000000000);
        S.Field(Repelled,0,2);S.Field(Strength,0,90000);S.Field(Warning,0,9000);S.Field(Breach,0,1);
    }
};
struct FieldMedic {
    // Job: absent, hired, first handover, paid. Patients 0..2 are villagers, 3..5 are guards.
    int Job=0,Load=-1,X=7400,Y=200,Half=0;
    Defender Body{};
    int Cover=0,Protection=0,Covered=0;
    // 0 alive, 1 loss, 2 and 3 hunts, 4 return, 5 paid. One vow per biome.
    int Vigil=0,CarryHalf=0;
    bool Evacuating=false;
    int Carrier=-1;
    // The guard carries the field litter, leaving the player's stretcher free.
    bool OnLitter()const{return Evacuating||Carrier>=0;}
    bool TakeByGuard(int I,const Outpost& Post){
        if(!Body.Bleed||OnLitter()||I<0||I>=2||!Post.Ready(I))return false;
        Carrier=I;return true;
    }
    // Only the hero's free stretcher can take a bleeding medic.
    bool Lift(bool Litter,bool Busy){
        if(!Litter||Busy||OnLitter()||!Body.Bleed)return false;
        Evacuating=true;return true;
    }
    // A handoff is atomic. Keep the guard carrying if the player is unavailable.
    bool Transfer(bool Litter,bool Busy){
        if(Carrier<0||!Litter||Busy||!Body.Bleed)return false;
        Carrier=-1;Evacuating=true;return true;
    }
    // Preserve fractional milliseconds across repeated pickups.
    bool Tick(int Delta){
        if(OnLitter()){
            const int Total=Delta+CarryHalf;
            CarryHalf=Total%2;Delta=Total/2;
        }
        if(!Body.Tick(Delta))return false;
        Evacuating=false;Carrier=-1;Cover=CarryHalf=0;
        if(!Vigil)Vigil=1;
        return true;
    }
    // Both first aid and the healer release the litter.
    void Recover(){
        Body={};Body.Rest=8000;Evacuating=false;Carrier=-1;CarryHalf=0;
    }
    // The clinic shares its cooldown across all patients.
    bool Attend(int& Cooldown){
        if(Cooldown||!Body.Bleed||Gap(Site(),Infirmary)>365.)return false;
        Recover();Cooldown=4000;return true;
    }
    // The second hunt takes place on the opposite watch.
    bool NeedsNight(int K)const{return (K%2==0)==(Vigil==2);}
    bool Hunt(int K,bool Night){
        if((Vigil!=2&&Vigil!=3)||Night!=NeedsNight(K))return false;
        ++Vigil;return true;
    }
    // Only the clinic can start the hunt or pay out the reward.
    bool Visit(){
        if(Vigil!=1&&Vigil!=4)return false;
        ++Vigil;return true;
    }
    bool Active()const{return Job&&Body.Health>0;}
    bool Assigned(int I)const{return I>=0&&I<2&&(Cover&(1<<I));}
    bool Toggle(int I,const Outpost& Post){
        if(I<0||I>=2||(!Assigned(I)&&(!Active()||!Post.Ready(I))))return false;
        Cover^=1<<I;return true;
    }
    bool Hit(bool Protected){
        if(!Active()||!Body.Hurt(Protected?8:32,0,0))return false;
        Load=-1;Covered=0;return true;
    }
    bool Treat(int& Bandages,int& Potions){
        if(!Job||Body.Dead()||Body.Health==100)return false;
        if(Bandages>0)--Bandages;
        else if(Potions>0)--Potions;
        else return false;
        Recover();return true;
    }
    bool ClaimCover(){
        if(Protection!=1)return false;
        Protection=2;return true;
    }
    template<class Archive> void SaveCover(Archive& S){
        Body.Save(S);S.Field(Cover,0,3);S.Field(Protection,0,2);S.Field(Covered,0,1);
    }
    XY Site()const{return {X*.1,Y*.1};}
    void Move(XY P){X=int(std::round(P.X*10));Y=int(std::round(P.Y*10));}
    bool Hire(bool Clinic,int& Coins,int& Bandages){
        if(!Clinic||(Job&&!Body.Dead())||Coins<25||Bandages<2)return false;
        Coins-=25;Bandages-=2;Job=std::max(Job,1);
        Body={};Move({740,20});Load=-1;Half=Covered=Cover=0;return true;
    }
    bool Handover(int Id){
        if(Id<0||Id!=Load)return false;
        Load=-1;
        if(Job==1)Job=2;
        if(Covered&&!Protection)Protection=1;
        Covered=0;
        return true;
    }
    bool Pay(){if(Job!=2)return false;Job=3;return true;}
    int Elapsed(int Id,int Delta){
        if(Load<0||Id!=Load)return Delta;
        const int Sum=Half+Delta;Half=Sum%2;return Sum/2;
    }
    template<class Archive> void Save(Archive& S){
        S.Field(Job,0,3);S.Field(Load,-1,6);S.Field(X,-64000,64000);S.Field(Y,-64000,64000);S.Field(Half,0,1);
    }
};
// Separate outing state so a save during the walk preserves the garden rotation.
struct HerbTrail {
    Defender Body{};
    int Carrier=-1,Half=0,Dressed=0,Rescue=0;
    bool Hero=false;
    // One grave per biome survives replacement hires. Keep the first loss fixed.
    int Vengeance=0,GraveX=0,GraveY=0;
    XY Grave()const{return {GraveX*.1,GraveY*.1};}
    void MarkLoss(){
        if(Vengeance)return;
        GraveX=X;GraveY=Y;Vengeance=1;
    }
    bool Swear(){if(Vengeance!=1)return false;Vengeance=2;return true;}
    // First kill reveals the trail. The second must be made after dark.
    bool TrackKill(bool Night){
        if(Vengeance!=2&&!(Vengeance==3&&Night))return false;
        ++Vengeance;return true;
    }
    bool PayVengeance(){if(Vengeance!=4)return false;Vengeance=5;return true;}
    template<class Archive> void SaveGrave(Archive& S){
        S.Field(Vengeance,0,5);S.Field(GraveX,-64000,64000);S.Field(GraveY,-64000,64000);
    }
    // A fallen herbalist loses the bundle, never the paid contract.
    bool Hit(bool Protected){
        if(!Phase||!Body.Hurt(Protected?12:34,0,0))return false;
        Phase=4;Harvest=Halt=Half=Dressed=0;return true;
    }
    // A field dressing buys time, but the clinic still needs a dose.
    int Seconds(bool MedicCarry)const{
        return (Body.Bleed*(Hero||Carrier>=0||MedicCarry?2:1)*(Dressed?2:1)+999)/1000;
    }
    bool Dress(int& Rolls){
        if(!Body.Bleed||Dressed||Rolls<=0)return false;
        --Rolls;Dressed=1;return true;
    }
    bool TickWound(int Delta,bool MedicCarry){
        if(Body.Bleed){
            const int Rate=(Hero||Carrier>=0||MedicCarry?1:2)*(Dressed?1:2);
            const int Sum=Half+Delta*Rate;Half=Sum%4;Delta=Sum/4;
        }
        if(!Body.Tick(Delta))return false;
        MarkLoss();Hero=false;Carrier=-1;Cover=Phase=Harvest=Dressed=Half=0;return true;
    }
    bool Admit(){
        if(!Body.Bleed||Gap(Site(),Infirmary)>365.)return false;
        Body={};Hero=false;Carrier=-1;Phase=Dressed=Half=Harvest=0;
        Rest=Task==2?90000:0;
        if(!Rescue)Rescue=1;
        return true;
    }
    bool ClaimRescue(){if(Rescue!=1)return false;Rescue=2;return true;}
    // Save the last safe position with the outing. Reassign ground responders on load.
    template<class Archive> void SaveWound(Archive& S){
        if(S.Reading){Hero=false;Carrier=-1;}
        Body.Save(S);S.Field(Half,0,3);S.Field(Dressed,0,1);S.Field(Rescue,0,2);
    }
    // Phase: home, outbound, gathering, returning with herbs, recalled.
    int Halt=0; // Recomputed from actual threats and escort proximity.
    int Phase=0,Task=0,Cover=0,X=5730,Y=1550,Harvest=0,Rest=0,Patch=0;
    XY Site()const{return {X*.1,Y*.1};}
    void Move(XY P){X=int(std::round(P.X*10));Y=int(std::round(P.Y*10));}
    // Clear of the palisade, towards this biome's hunting grounds.
    XY Bed(int K)const{
        return {573.+(K%3-1)*180.+(Patch==1?240.:Patch==2?-240.:0.),2200.+(K%5)*135.};
    }
    bool Assigned(int I)const{return I>=0&&I<2&&(Cover&(1<<I));}
    bool Toggle(int I,const Outpost& Post){
        if(I<0||I>=2||(!Assigned(I)&&!Post.Ready(I)))return false;
        Cover^=1<<I;return true;
    }
    // The player leads the contract. Further trips require a healthy escort.
    bool Start(XY From,bool Staffed,int Doses){
        if(!Body.Health||Phase||Task==1||Rest||Doses>20||(Task==2&&(!Staffed||Doses>10)))return false;
        Move(From);Phase=1;Harvest=Patch=0;return true;
    }
    bool Recall(){
        if(Phase!=1&&Phase!=2)return false;
        Phase=4;Harvest=0;return true;
    }
    // Only uninterrupted safe work at the rare plant produces a bundle.
    void Gather(int K,int Delta,bool Safe){
        if(Phase!=2)return;
        if(!Safe){Harvest=0;return;}
        Harvest=std::min(6000,Harvest+Delta);
        if(Harvest>=3000+(K%4)*1000)Phase=3;
    }
    bool Finish(int& Doses){
        if(Phase!=3&&Phase!=4)return false;
        const bool Success=Phase==3;
        Phase=Harvest=Halt=0;
        if(Success){
            Doses=std::min(23,Doses+3);
            if(!Task)Task=1;
        }
        Rest=Task==2?90000:0;
        return Success;
    }
    bool Claim(){if(Task!=1)return false;Task=2;Rest=90000;return true;}
    template<class Archive> void Save(Archive& S){
        if(S.Reading)Halt=0;
        S.Field(Phase,0,4);S.Field(Task,0,2);S.Field(Cover,0,3);
        S.Field(X,-64000,64000);S.Field(Y,-64000,64000);
        S.Field(Harvest,0,6000);S.Field(Rest,0,90000);S.Field(Patch,0,2);
    }
};
// Growth is stored as progress, so an upgrade never discards a partial crop.
struct HerbGarden {
    // Siege lasts until the garden raider dies, the settlement falls or dawn breaks.
    int Siege=0,Damage=0,Cover=0,Defense=0,Rebuild=0;
    // -1 means never installed. A spent snare and broken rails are repairable.
    // Extra ranks start at zero so existing v37 installations stay at tier I.
    int Rails=0,Spikes=0,UpgradePaid=0;
    // Reinforced rails absorb 12, 18 or 24 seconds of attack.
    int FenceMax()const{return 12000+6000*Rails;}
    // Non-projectile damage, before the creature's armour and survival gifts.
    int SpikeDamage()const{return 22+24*Spikes;}
    // Higher tiers use local material from the same biome as the base trap.
    int UpgradeCost(int K,bool Snare)const{return RepairCost(K)+(Snare?Spikes:Rails);}
    // Require a repaired, armed installation. No spending on failed upgrades.
    bool Upgrade(bool Snare,int K,const Outpost& Post,int& Wood,int& Rock,int& Local){
        int& Rank=Snare?Spikes:Rails;
        if(!Level||Ruined()||Siege||Post.Active()||Rank>=2||(Snare?Trap!=1:Fence!=FenceMax()))return false;
        const int Goods=UpgradeCost(K,Snare);
        if(Wood<2+Rank||Rock<1+Rank||Local<Goods)return false;
        Wood-=2+Rank;Rock-=1+Rank;Local-=Goods;
        ++Rank;
        if(!Snare)Fence=FenceMax();
        return true;
    }
    // Alternate the specialist tier between settlements.
    bool ClaimUpgrade(int K){
        if(UpgradePaid||Rails<1+K%2||Spikes<2-K%2)return false;
        UpgradePaid=1;return true;
    }
    // Three extra words per biome precede the v37 works block.
    template<class Archive> void SaveRanks(Archive& S){
        S.Field(Rails,0,2);S.Field(Spikes,0,2);S.Field(UpgradePaid,0,1);
    }
    int Fence=-1,Trap=-1,DelayMs=0,WorkMs=0,Secured=0;
    // 0 standard, 1 venom, 2 snare, 3 fire. Built modules can be swapped for free.
    int Kind=0,Modules=0,WorkshopPaid=0,PoisonMs=0,DetourMs=0,SideStep=0;
    // Manufacture one module or mount an already owned one on an armed base.
    bool Assemble(int Type,int K,const Outpost& Post,int& Iron,int& Wire,int& Goods){
        if(!Level||Ruined()||Siege||Post.Active()||Trap!=1||Type<0||Type>3||Kind==Type)return false;
        if(Type&&!(Modules&(1<<Type))){
            const int Metal=Type==3?2:1,Coils=Type==2?2:1;
            if(Iron<Metal||Wire<Coils||Goods<RepairCost(K))return false;
            Iron-=Metal;Wire-=Coils;Goods-=RepairCost(K);Modules|=1<<Type;
        }
        Kind=Type;return true;
    }
    // A different pair of modules is commissioned in each region.
    bool ClaimWorkshop(int K){
        if(WorkshopPaid||!(Modules&(1<<(1+K%3)))||!(Modules&(1<<(1+(K+1)%3))))return false;
        WorkshopPaid=1;return true;
    }
    // Knowledge belongs to the local pack, separately for each mounted trap.
    int Familiar[4]{},HiddenTrap=0,MaskJob=0,BrokenTrap=0,BreakMs=0;
    // 0 waiting, 1 approaching the dummy, 2 following the trail, 3 failed, 4 reached.
    int Bait=0,Decoy=0,LurePhase=0,LureMs=0,LureJob=0;
    // Separate pack memories and reusable designs for scent and dummy.
    int SeenLure[6]{},LureTier[2]{},TrickJob=0,TrickAttempt=0;
    int Variant[2]{},AgeFrom[6]{},ConfuseJob=0,ConfuseAttempt=0;
    // Keep the original bait and dummy in slots 0 and 1 for v43.
    int Pattern(int I)const{return I+2*Variant[I];}
    // Cycle the design without losing upgrades or the memory of prior patterns.
    bool ChangePattern(bool Fake,const Outpost& Post){
        if(!Level||Ruined()||Siege||Post.Active())return false;
        int& V=Variant[int(Fake)];V=(V+1)%3;return true;
    }
    // A switch only fools the pack when it remembers a different design better.
    bool LessKnown(int I)const{
        for(int N=I;N<6;N+=2)if(SeenLure[N]>SeenLure[Pattern(I)])return true;
        return false;
    }
    // Use the dawn-based calendar, including days elapsed away from the hamlet.
    void FadeLures(int Day){
        if(Day<=0)return;
        for(int N=0;N<6;++N){
            if(!SeenLure[N])continue;
            if(!AgeFrom[N]||Day<AgeFrom[N])AgeFrom[N]=Day;
            const int Steps=(Day-AgeFrom[N])/3;
            SeenLure[N]=std::max(0,SeenLure[N]-Steps);
            AgeFrom[N]=SeenLure[N]?AgeFrom[N]+3*Steps:0;
        }
    }
    // Award a new contract only after a hit with the less familiar pattern.
    bool ClaimConfusion(){
        if(ConfuseJob!=1)return false;
        ConfuseJob=2;return true;
    }
    // Four extra memories, six day markers, two choices and two contract fields.
    template<class Archive> void SavePatterns(Archive& S){
        for(int N=2;N<6;++N)S.Field(SeenLure[N],0,3);
        for(int& Day:AgeFrom)S.Field(Day,0,1000000001);
        for(int& V:Variant)S.Field(V,0,2);
        S.Field(ConfuseJob,0,2);S.Field(ConfuseAttempt,0,1);
    }
    // Improve the placed lure and all future copies in this settlement.
    bool RefineLure(bool Fake,int K,const Outpost& Post,int& Material,int& Goods){
        int& Tier=LureTier[int(Fake)];
        if(!Level||Ruined()||Siege||Post.Active()||Trap!=1||!HiddenTrap||!(Fake?Decoy:Bait)||Tier>=2)return false;
        const int Need=RepairCost(K)+Tier;
        if(Material<2+Tier||Goods<Need)return false;
        Material-=2+Tier;Goods-=Need;++Tier;return true;
    }
    // A repeat encounter costs fifteen points. Better designs recover ten per tier.
    int Appeal(bool Fake)const{
        const int I=int(Fake);
        return (Fake?60:75)+10*LureTier[I]-15*SeenLure[Pattern(I)];
    }
    // Only a successful hit with the requested familiar lure qualifies.
    bool ClaimTrick(){
        if(TrickJob!=1)return false;
        TrickJob=2;return true;
    }
    // Keep mid-approach eligibility across saves without learning a second time.
    template<class Archive> void SaveTrick(Archive& S){
        for(int I=0;I<2;++I)S.Field(SeenLure[I],0,3);
        for(int& Value:LureTier)S.Field(Value,0,2);
        S.Field(TrickJob,0,2);S.Field(TrickAttempt,0,1);
    }
    // Craft and place a single-use lure without charging twice for an occupied spot.
    bool PrepareLure(bool Fake,int K,const Outpost& Post,int& Material,int& Goods){
        int& Placed=Fake?Decoy:Bait;
        if(!Level||Ruined()||Trap!=1||!HiddenTrap||Siege||Post.Active()||Placed||Material<1||Goods<RepairCost(K))return false;
        --Material;Goods-=RepairCost(K);Placed=1;return true;
    }
    // A visible dummy draws attention away from the hidden pressure plate.
    int Attraction()const{
        if(!Bait||!Decoy)return Bait?Appeal(false):Decoy?Appeal(true):0;
        const int A=Appeal(false),B=Appeal(true);
        return std::min(100,std::max(A,B)+std::min(A,B)/2);
    }
    // The two destinations correspond to the visible prop and the concealed trap.
    XY LurePoint()const{return LurePhase==1?XY{420,-65}:XY{475,125};}
    // One roll on first approach. A failed lure falls back to normal recognition.
    bool Scent(int Roll,int K=0,int Day=0){
        if(!Siege||Trap!=1||!HiddenTrap||SideStep||LurePhase||!Attraction())return false;
        FadeLures(Day);
        const int Chance=Attraction(),Required=K%2;
        TrickAttempt=(Required?Decoy:Bait)&&SeenLure[Pattern(Required)]>0&&LureTier[Required]>0;
        ConfuseAttempt=(Required?Bait:Decoy)&&LessKnown(1-Required);
        for(int I=0;I<2;++I)if(I?Decoy:Bait){
            const int N=Pattern(I);
            SeenLure[N]=std::min(3,SeenLure[N]+1);
            AgeFrom[N]=Day;
        }
        if(Roll>=Chance){LurePhase=3;Bait=Decoy=TrickAttempt=ConfuseAttempt=0;return false;}
        LurePhase=Decoy?1:2;return true;
    }
    // Require physical arrival at each destination. A blocked animal resumes its attack.
    bool FollowLure(int Delta,bool Reached){
        if(!Siege||Delta<=0||(LurePhase!=1&&LurePhase!=2))return false;
        LureMs+=Delta;
        if(LureMs>=6000){
            Bait=Decoy=LureMs=TrickAttempt=ConfuseAttempt=0;LurePhase=3;return false;
        }
        if(!Reached)return true;
        if(LurePhase==1){Decoy=0;LurePhase=2;return true;}
        LurePhase=4;Bait=0;SideStep=3;
        Familiar[Kind]=std::min(3,Familiar[Kind]+1);
        return false;
    }
    // A reward requires an actual concealed hit after the approach.
    bool ClaimLure(){
        if(LureJob!=1)return false;
        LureJob=2;return true;
    }
    // Five words per settlement before the v40 block.
    template<class Archive> void SaveLure(Archive& S){
        S.Field(Bait,0,1);S.Field(Decoy,0,1);S.Field(LurePhase,0,4);
        S.Field(LureMs,0,5999);S.Field(LureJob,0,2);
    }
    // Cover an armed trap once outside combat. Changing the insert preserves the cover.
    bool Conceal(int K,const Outpost& Post,int& Goods){
        if(!Level||Ruined()||Trap!=1||HiddenTrap||Siege||Post.Active()||Goods<RepairCost(K))return false;
        Goods-=RepairCost(K);HiddenTrap=1;return true;
    }
    // A successful concealed hit qualifies once, even if the monster survives.
    bool ClaimMask(){
        if(MaskJob!=1)return false;
        MaskJob=2;return true;
    }
    // Experienced packs recognise an exposed design more often, up to three observations.
    int Recognition()const{
        return std::max(5,45-10*Spikes+15*Familiar[Kind]-40*HiddenTrap);
    }
    // Reach the trap before breaking it. A blocked or interrupted approach times out.
    bool Sabotage(int Delta,bool InReach){
        if(!Siege||SideStep!=4||Trap!=1||Delta<=0)return false;
        const int Slice=std::min(Delta,6000-DetourMs);
        DetourMs+=Slice;
        BreakMs=InReach?BreakMs+Slice:0;
        if(BreakMs>=1500){
            BrokenTrap=1;Trap=HiddenTrap=DelayMs=SideStep=BreakMs=DetourMs=0;
            return true;
        }
        if(DetourMs>=6000){SideStep=3;BreakMs=DetourMs=0;}
        return false;
    }
    // Eight words before the v39 block. Never reroll an encounter on load.
    template<class Archive> void SaveMask(Archive& S){
        for(int& Value:Familiar)S.Field(Value,0,3);
        S.Field(HiddenTrap,0,1);S.Field(MaskJob,0,2);S.Field(BrokenTrap,0,1);S.Field(BreakMs,0,1499);
    }
    // One decision per raid. 2 bypassed, 3 triggered or blocked, 4 attacking the trap.
    bool Avoid(int Delta,int Roll,int Direction,bool Reached){
        if(!Siege||Trap!=1||SideStep==2||SideStep==3)return false;
        if(!SideStep){
            const int Chance=Recognition();
            const int Prior=Familiar[Kind];
            Familiar[Kind]=std::min(3,Prior+1);
            SideStep=Roll>=Chance?3:Prior&&Roll<Chance/2?4:Direction;
        }
        if(SideStep==4)return true;
        if(SideStep==3)return false;
        if(Reached){SideStep=2;HiddenTrap=0;return false;}
        DetourMs+=Delta;
        if(DetourMs>=2600){SideStep=3;DetourMs=2600;return false;}
        return true;
    }
    // Return the combined damage for all elapsed one-second pulses.
    int PoisonTick(int Delta){
        if(!Siege||!PoisonMs||Delta<=0)return 0;
        const int Before=(PoisonMs+999)/1000;
        PoisonMs=std::max(0,PoisonMs-Delta);
        return (Before-(PoisonMs+999)/1000)*(8+4*Spikes);
    }
    // Mechanical traps trade immediate damage for restraint or poison.
    int Impact()const{return Kind==3?SpikeDamage()+35:Kind?SpikeDamage()/2:SpikeDamage();}
    // Store module ownership, applied effects and the single avoidance attempt.
    template<class Archive> void SaveModules(Archive& S){
        S.Field(Kind,0,3);S.Field(Modules,0,14);S.Field(WorkshopPaid,0,1);
        S.Field(PoisonMs,0,5000);S.Field(DetourMs,0,5999);S.Field(SideStep,-1,4);
    }

    // Local fibre or stone anchors the snare. Only charge for a completed action.
    bool Fortify(bool Snare,int K,const Outpost& Post,int& Wood,int& Rock,int& Local){
        if(!Level||Ruined()||Siege||Post.Active())return false;
        const int Planks=Snare?1:Fence<0?3:1;
        const int Blocks=Snare||Fence<0?1:0;
        const int Goods=Snare?RepairCost(K):0;
        if((Snare?Trap>0:Fence==FenceMax())||Wood<Planks||Rock<Blocks||Local<Goods)return false;
        Wood-=Planks;Rock-=Blocks;Local-=Goods;
        if(Snare){Trap=1;BrokenTrap=0;}else Fence=FenceMax();
        WorkMs=0;
        if(Fence>0&&Trap>0&&!Secured)Secured=1;
        return true;
    }
    // One payout per settlement, even if a later raid consumes both defences.
    bool ClaimSecurity(){
        if(Secured!=1)return false;
        Secured=2;return true;
    }
    // A watchman can restore existing installations only, outside combat.
    bool NeedsWork(const Outpost& Post)const{
        return Level&&!Ruined()&&!Siege&&!Post.Active()&&((Fence>=0&&Fence<FenceMax())||Trap==0);
    }
    // One worker per garden. Fix rails before resetting the snare.
    bool Mend(int Delta,const Outpost& Post){
        if(!NeedsWork(Post)||Delta<=0)return false;
        WorkMs+=Delta;
        if(WorkMs<8000)return false;
        WorkMs=0;
        if(Fence>=0&&Fence<FenceMax())Fence=FenceMax();
        else if(BrokenTrap)BrokenTrap=0;
        else Trap=1;
        if(Fence>0&&Trap>0&&!Secured)Secured=1;
        return true;
    }
    // Apply only time left after the snare and the rails absorb the attack.
    bool AttackBeds(int Delta,bool Protected){
        if(!Siege||Ruined()||Delta<=0)return false;
        if(Trap==1&&SideStep!=2){
            if(HiddenTrap&&LurePhase==4){
                if(!LureJob)LureJob=1;
                if(TrickAttempt&&!TrickJob)TrickJob=1;
                if(ConfuseAttempt&&!ConfuseJob)ConfuseJob=1;
            }
            TrickAttempt=ConfuseAttempt=0;
            if(HiddenTrap&&!MaskJob)MaskJob=1;
            Bait=Decoy=0;
            HiddenTrap=0;Trap=0;DelayMs=Kind==2?10000:Kind==3?3000:6000;
            if(Kind==1)PoisonMs=5000;
        }
        const int Held=std::min(Delta,DelayMs);
        DelayMs-=Held;Delta-=Held;
        if(Fence>0){
            const int Hit=std::min(Delta,Fence);
            Fence-=Hit;Delta-=Hit;
        }
        return Trample(Delta,Protected);
    }
    // Five words per biome precede the v36 raid block.
    template<class Archive> void SaveWorks(Archive& S){
        S.Field(Fence,-1,FenceMax());S.Field(Trap,-1,1);S.Field(DelayMs,0,10000);
        S.Field(WorkMs,0,7999);S.Field(Secured,0,2);
    }
    XY Gate()const{return {575,200};}
    int Durability()const{return (12+4*Level)*1000;}
    bool Ruined()const{return Level&&Damage>=Durability();}
    bool Assigned(int I)const{return I>=0&&I<2&&(Cover&(1<<I));}
    bool Toggle(int I,const Outpost& Post){
        if(!Level||I<0||I>=2||(!Assigned(I)&&!Post.Ready(I)))return false;
        Cover^=1<<I;return true;
    }
    bool BeginRaid(){
        if(!Level||Ruined()||Siege)return false;
        Siege=1;Damage=WorkMs=DelayMs=PoisonMs=DetourMs=SideStep=BreakMs=LureMs=LurePhase=TrickAttempt=ConfuseAttempt=0;return true;
    }
    // A defender in reach reduces trampling. Stored medicines and cuttings survive.
    bool Trample(int Delta,bool Protected){
        if(!Siege||Ruined()||Delta<=0)return false;
        Damage=std::min(Durability(),Damage+(Protected?(Delta+1)/2:Delta));
        if(!Ruined())return false;
        Growth=Process=0;return true;
    }
    bool EndRaid(bool Killed){
        if(!Siege)return false;
        if(LurePhase)Bait=Decoy=0;
        Siege=DelayMs=PoisonMs=DetourMs=SideStep=BreakMs=LureMs=LurePhase=TrickAttempt=ConfuseAttempt=0;
        if(Ruined())return false;
        Damage=0;
        if(!Killed||Defense)return false;
        Defense=1;return true;
    }
    bool ClaimDefense(){
        if(Defense!=1)return false;
        Defense=2;return true;
    }
    // All repairs use local materials, only the first one pays a contract.
    int RepairCost(int K)const{return 1+K%3;}
    bool Repair(int K,const Outpost& Post,int& Timber,int& Stone,int& Local){
        if(!Ruined()||Siege||Post.Active()||Timber<Level+1||Stone<Level||Local<RepairCost(K))return false;
        Timber-=Level+1;Stone-=Level;Local-=RepairCost(K);
        Damage=0;
        if(!Rebuild)Rebuild=1;
        return true;
    }
    bool ClaimRepair(){
        if(Rebuild!=1)return false;
        Rebuild=2;return true;
    }
    template<class Archive> void SaveRaid(Archive& S){
        S.Field(Siege,0,1);S.Field(Damage,0,24000);S.Field(Cover,0,3);
        S.Field(Defense,0,2);S.Field(Rebuild,0,2);
    }
    int Level=0,Planted=0,Growth=0,Process=0,Strong=0,Produced=0,Paid=0;
    // Raised beds, irrigation, then a drying rack. Pay only for a complete upgrade.
    bool Build(bool Clinic,int& Timber,int& Stone){
        if(!Clinic||Siege||Ruined()||Level>=3||Timber<2+Level||Stone<1+Level)return false;
        Timber-=2+Level;Stone-=1+Level;++Level;return true;
    }
    int Cost(int K)const{return 2+K%3;}
    int Target(int K)const{return 2+(K/2)%3;}
    // The first successful outing supplies permanent cuttings of the local species.
    bool Sow(int K,bool Staffed,bool Cuttings,int& Local){
        if(!Level||Siege||Ruined()||Planted||!Staffed||!Cuttings||Local<Cost(K))return false;
        Local-=Cost(K);Planted=1;return true;
    }
    int YieldCount()const{return Level==3?2:1;}
    int GrowMs()const{return (72000-Growth+Level)/(Level+1);}
    bool Full()const{return Strong+2*YieldCount()>12;}
    bool Working()const{return !Ruined()&&Planted&&Growth==72000&&!Full();}
    // Return the milliseconds available for ordinary brewing. A batch uses six
    // seconds to harvest and six to distill. Strong counts individual treatments.
    int Advance(int Delta){
        if(!Planted||Ruined()||Delta<=0)return Delta;
        int Free=0;
        while(Delta>0){
            const int Grow=std::min(Delta,GrowMs());
            Growth=std::min(72000,Growth+Grow*(Level+1));
            Delta-=Grow;Free+=Grow;
            if(Full())return Free+Delta;
            const int Work=std::min(Delta,12000-Process);
            Process+=Work;Delta-=Work;
            if(Process==12000){
                Strong+=2*YieldCount();Produced=std::min(4,Produced+YieldCount());
                Growth=Process=0;
            }
        }
        return Free;
    }
    bool Claim(int K){
        if(Paid||Produced<Target(K))return false;
        Paid=1;return true;
    }
    template<class Archive> void Save(Archive& S){
        S.Field(Level,0,3);S.Field(Planted,0,1);S.Field(Growth,0,72000);S.Field(Process,0,11999);
        S.Field(Strong,0,12);S.Field(Produced,0,4);S.Field(Paid,0,1);
    }
};
// One unit pays for one treatment. Reserve space above 16 for four delivered and three foraged doses.
struct Dispensary {
    HerbTrail Trail{};
    HerbGarden Plot{};
    int Available()const{return Doses+Plot.Strong;}
    int Doses=0,Hired=0,Herbs=0,Work=0,Brewed=0,Paid=0;
    // Manual deposits stop at eight to reserve capacity for brewing and deliveries.
    bool Deposit(int& Bandages,int& Potions){
        if(Doses>=8)return false;
        if(Bandages>0)--Bandages;
        else if(Potions>0)--Potions;
        else return false;
        ++Doses;return true;
    }
    bool Hire(int& Gold,int& Meals){
        if(Hired||Gold<20||Meals<1)return false;
        Gold-=20;--Meals;Hired=1;
        if(Trail.Body.Dead()){Trail.Body={};Herbs=Work=0;}
        return true;
    }
    // Two six-second rounds in the garden, then one six-second brewing stage.
    void Tick(int Delta){
        if(!Hired||Delta<=0)return;
        Trail.Rest=std::max(0,Trail.Rest-Delta);
        if(Trail.Phase)return;
        Delta=Plot.Advance(Delta);
        if(Doses>=16)return;
        Work+=Delta;
        while(Work>=6000){
            Work-=6000;
            if(++Herbs<3)continue;
            Herbs=0;Brewed=std::min(4,Brewed+1);
            if(++Doses==16){Work=0;break;}
        }
    }
    // Wall-clock estimate in unpaused gameplay, rounded up.
    int SecondsLeft()const{
        int Until=(3-Herbs)*6000-Work;
        if(Plot.Planted&&!Plot.Ruined()&&Plot.GrowMs()<Until)Until=Plot.GrowMs()+12000-Plot.Process;
        return (Until+999)/1000;
    }
    // Walk from the still to each bed and back before the next stage.
    XY Position()const{return Trail.Phase?Trail.Site():Garden();}
    XY Garden()const{
        if(Plot.Working()){
            const double T=std::clamp(std::min(Plot.Process,6000-Plot.Process)/1800.,0.,1.);
            return {573.,155.+T*(75.+100.*(Plot.Level-1))};
        }
        const double T=Herbs==2||Doses>=16?0.:std::min(1.,std::min(Work,6000-Work)/1800.);
        return {573.,155.+T*(Herbs==0?130.:245.)};
    }
    int Goal(int K)const{return 2+K%3;}
    int Samples(int K)const{return 1+K%2;}
    bool Complete(int K,int& Local){
        if(!Hired||Paid||Brewed<Goal(K)||Local<Samples(K))return false;
        Local-=Samples(K);Paid=1;return true;
    }
    template<class Archive> void Save(Archive& S){
        S.Field(Doses,0,23);S.Field(Hired,0,1);S.Field(Herbs,0,2);
        S.Field(Work,0,5999);S.Field(Brewed,0,4);S.Field(Paid,0,1);
    }
};
struct Journey {
    Dispensary Pharmacy{};
    FieldMedic Medic{};
    int Remaining(int Id)const{
        if(Id==6)return !Pharmacy.Trail.Hero&&Pharmacy.Trail.Carrier<0?Pharmacy.Trail.Body.Bleed:0;
        if(Id<0||Id>=6)return 0;
        if(Id<3)return Moving()&&Id!=Carried?Bleed[Id]:0;
        const int I=Id-3;
        return Post.Posted(I)&&Post.Evac!=I?Post.Crew[I].Bleed:0;
    }
    XY Casualty(int Id,int K,int Step)const{
        if(Id==6)return Pharmacy.Trail.Site();
        if(Id<3)return Get(Id);
        const auto& D=Post.Crew[Id-3];
        const double A=Sites[K].Angle*.017453292519943295;
        return {double(Direction(Step)*Span)+D.X*std::cos(A)+D.Y*std::sin(A),D.Y*std::cos(A)-D.X*std::sin(A)};
    }
    int Dispatch(int K,int Step,int Skip=-1)const{
        if(!Clinic||!Medic.Active())return -1;
        int First=-1;
        for(int I=0;I<7;++I){
            if(I==Skip||Remaining(I)<=0||Gap(Casualty(I,K,Step),Infirmary)<=365.)continue;
            if(First<0||Remaining(I)<Remaining(First))First=I;
        }
        return First;
    }
    void Transport(int K,int Step){
        const int Id=Medic.Load;
        if(Id<0)return;
        if(Remaining(Id)<=0){Medic.Load=-1;return;}
        const XY P=Medic.Site();
        if(Id==6){Pharmacy.Trail.Move(P);return;}
        if(Id<3){Put(Id,P);return;}
        const auto World=At(K,P.X,P.Y),Home=Goal(K,Step);
        auto& D=Post.Crew[Id-3];
        D.X=int(std::round(World.X-Home.X));D.Y=int(std::round(World.Y-Home.Y));
    }
    Outpost Post{};
    bool Inhabited()const{return (Stage>=3&&Lost()<People)||Repair==3;}
    int Clinic=0,Repair=0,RestMs=0;
    int Expansion=0,Delivery=0;
    // Improved facilities shorten the cooldown for all three patient groups.
    int TreatmentMs()const{return 4000-Expansion*1000-(Delivery==2?500:0);}
    bool Expand(int& Timber,int& Stone){
        if(!Clinic||Expansion>=2||Timber<Expansion+3||Stone<Expansion+2)return false;
        Timber-=Expansion+3;Stone-=Expansion+2;++Expansion;
        RestMs=std::min(RestMs,TreatmentMs());return true;
    }
    // Local material first, then a bundle of dressings and medicine.
    int LocalCost(int K)const{return 2+K%3;}
    int Dressings(int K)const{return 1+K%2;}
    int Remedies(int K)const{return 1+(K/2)%2;}
    bool Deliver(int K,int& Local,int& Bandages,int& Potions){
        if(!Clinic||Delivery>=2)return false;
        if(!Delivery){
            if(Local<LocalCost(K))return false;
            Local-=LocalCost(K);
        }else{
            if(Pharmacy.Doses+Dressings(K)+Remedies(K)>23)return false;
            if(Bandages<Dressings(K)||Potions<Remedies(K))return false;
            Bandages-=Dressings(K);Potions-=Remedies(K);
            Pharmacy.Doses+=Dressings(K)+Remedies(K);
        }
        ++Delivery;RestMs=std::min(RestMs,TreatmentMs());return true;
    }
    // A loaded medic and a guard cannot claim the same patient.
    bool LiftHerbalist(int I){
        auto& T=Pharmacy.Trail;
        if(I<0||I>=2||!Post.Ready(I)||Medic.Load==6||!Remaining(6))return false;
        T.Carrier=I;return true;
    }
    bool TickHerbalist(int Delta){
        auto& T=Pharmacy.Trail;
        if(!Pharmacy.Hired||!T.TickWound(Delta,Medic.Load==6))return false;
        if(Medic.Load==6)Medic.Load=-1;
        Pharmacy.Hired=0;return true;
    }
    // A single shared queue. IDs 0..2 are villagers, 3..5 guards, 6 the field medic, 7 the herbalist.
    int TreatAtWard(XY Ward,int Delta){
        if(!Clinic||Delta<=0)return -1;
        if(!Pharmacy.Available()){RestMs=std::max(0,RestMs-Delta);return -1;}
        const int Guard=Post.AttendGuard(Ward,RestMs,Delta);
        const int Patient=Guard>=0?Guard+3:Medic.Attend(RestMs)?6:
            !RestMs&&Pharmacy.Trail.Admit()?7:Attend(Delta,false);
        if(Patient>=0){
            const bool Strong=Pharmacy.Plot.Strong>0;
            if(Strong)--Pharmacy.Plot.Strong;else --Pharmacy.Doses;
            RestMs=TreatmentMs()/(Strong?2:1);
        }
        return Patient;
    }
    int HalfTick=0;
    // Treatment is local to the clinic. A patient on the road elsewhere cannot block it.
    int Attend(int Delta,bool Advance=true){
        if(!Clinic||Delta<=0||!Moving())return -1;
        if(Advance)RestMs=std::max(0,RestMs-Delta);
        if(RestMs)return -1;
        int Patient=-1;
        for(int I=0;I<People;++I){
            if(Bleed[I]<=0||Gap(Get(I),Infirmary)>365.)continue;
            if(Patient<0||Bleed[I]<Bleed[Patient])Patient=I;
        }
        if(Patient>=0){
            Bleed[Patient]=0;
            if(Carried==Patient)Carried=-1;
            Exposure=-8000;RestMs=TreatmentMs();
        }
        return Patient;
    }
    // 0 not started, 1 to shelter/camp, 2 return for supplies, 3 arrived, 4 escort paid, 5 both paid.
    int Stage=0,Score=0;
    int X[People]{},Y[People]{};
    // Zero is healthy, positive is remaining bleed time, -1 is permanent loss.
    int Bleed[People]{},Raid=0,Dressing=1,Exposure=0;
    // Transport ends on load at the last checked ground position.
    int Carried=-1;
    int Vow=0,Slain=0,Quota=0;
    bool Swear(){
        if(Vow||!Lost())return false;
        Vow=1;Quota=Lost();Slain=0;return true;
    }
    void Avenge(){
        if(Vow==1&&++Slain>=Quota)Vow=2;
    }
    bool FinishVow(){
        if(Vow!=2)return false;
        Vow=3;return true;
    }
    bool Lift(){
        if(Carried>=0||!Moving()||Urgent()<0)return false;
        Carried=Urgent();return true;
    }
    int Lost()const{int N=0;for(int B:Bleed)N+=B<0;return N;}
    int Urgent()const{
        if(Carried>=0&&Carried<People&&Bleed[Carried]>0)return Carried;
        int Id=-1;
        for(int I=0;I<People;++I)if(I!=Medic.Load&&Bleed[I]>0&&(Id<0||Bleed[I]<Bleed[Id]))Id=I;
        return Id<0&&Medic.Load>=0&&Medic.Load<3&&Bleed[Medic.Load]>0?Medic.Load:Id;
    }
    int Leader()const{
        const int W=Urgent();
        return W>=0?W:Bleed[1]>=0?1:Bleed[0]>=0?0:2;
    }
    bool Moving()const{return Lost()<People&&(Stage==1||Stage==2);}
    void Risk(int Delta,int Target,bool Litter=false){
        if(!Moving()||Delta<=0)return;
        for(int I=0;I<People;++I){
            int& B=Bleed[I];
            if(B<=0)continue;
            int Cost=Medic.Elapsed(I,Delta);
            if(Litter&&Carried==I){
                Cost=(Delta+HalfTick)/2;HalfTick=(Delta+HalfTick)%2;
            }
            B=B<=Cost?-1:B-Cost;
        }
        if(Carried>=0&&Bleed[Carried]<=0)Carried=-1;
        if(Target<0||Target>=People||Bleed[Target]!=0){Exposure=std::min(0,Exposure+Delta);return;}
        if((Exposure+=Delta)>=4000){Bleed[Target]=45000;Exposure=-8000;}
    }
    template<class Count> bool Treat(Count& Stock){
        const int I=Urgent();
        if(I<0)return false;
        if(Dressing)--Dressing;
        else if(Stock>0)--Stock;
        else return false;
        Carried=-1;Bleed[I]=0;Exposure=-8000;return true;
    }
    template<class Archive> void SaveRisk(Archive& S){
        for(int& B:Bleed)S.Field(B,-1,45000);
        S.Field(Raid,0,1);S.Field(Dressing,0,1);S.Field(Exposure,-8000,3999);
    }
    int Done()const{return Stage>=4?Stage-3:0;}
    static int Reaction(double Nearest,bool Far){
        return Nearest<430.?3:Nearest<850.?2:Far?1:0;
    }
    XY Get(int I)const{return {X[I]*.1,Y[I]*.1};}
    void Put(int I,XY P){X[I]=int(std::round(P.X*10));Y[I]=int(std::round(P.Y*10));}
    void Begin(int Step,int Time){
        if(Stage||!Direction(Step))return;
        Stage=Time>=EndMs?2:1;
        for(int I=0;I<People;++I){
            XY P=Stop(0,I);P.X+=Distance(Time,I)*Direction(Step);Put(I,P);
        }
    }
    void Credit(bool NearFamily){
        if(Lost()<People&&Stage>0&&Stage<5)Score=std::min(2,Score+(NearFamily?2:1));
    }
    int Claim(){
        if(Lost()==People)return 0;
        if(Stage==3){Stage=4;return 1;}
        if(Stage==4&&Score==2){Stage=5;return 2;}
        return 0;
    }
    template<class Archive> void Save(Archive& S){
        S.Field(Stage,0,5);S.Field(Score,0,2);
        for(int I=0;I<People;++I){S.Field(X[I],-19200,19200);S.Field(Y[I],-4900,1250);}
    }
};
inline Point Position(const Journey& J,int K,int Step,int Ms,int I){
    if(!J.Stage)return Walker(K,Step,Ms,I);
    const XY P=J.Get(I);return At(K,P.X,P.Y);
}
}
