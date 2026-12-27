#pragma once
#include "MiraState.h"
#include "SurvivalExpedition.h"
#include "SurvivalStoryModel.h"
#include "HousePlan.h"
#include "SurvivalHero.h"
#include "SurvivalFireModel.h"
#include "SurvivalHarvestModel.h"
#include "SurvivalAvatarModel.h"
#include <vector>
#include <cstdint>

namespace DzWorld {
using SurvivalInventory::Item;
using SurvivalInventory::Model;
using SurvivalBuild::Piece;
/** Fixed-width integer stream. All values are checked before committing a restore. */
struct Stream {
    std::vector<int> Words;
    size_t Offset=0;
    bool Reading=false,Good=true;
    /** Validate and transfer a bounded integer, enum or flag. */
    template<class T> void Field(T& Value,int Low,int High) {
        if(!Good) return;
        if(Reading && Offset>=Words.size()){Good=false;return;}
        const int N=Reading?Words[Offset++]:static_cast<int>(Value);
        if(N<Low || N>High){Good=false;return;}
        if(Reading) Value=static_cast<T>(N); else Words.push_back(N);
    }
};
/** Private model adapters keep the on-disk format independent of memory layout. */
struct Codec {
    static bool UsesRegional(const Model& Pack,const SurvivalEquipment::Outfit& Gear){
        if(Gear.Fabric || Gear.Trim)return true;
        for(int i=0;i<SurvivalInventory::Slots;++i)if(SurvivalInventory::HarnessRank(Pack.Get(i).Type)>=0)return true;
        for(int i=0;i<6;++i)if(SurvivalInventory::HarnessRank(Gear.Get(i))>=0)return true;
        return false;
    }
    static bool UsesHarness(const Model& Pack,const SurvivalEquipment::Outfit& Gear,const SurvivalStory::Model& Story){
        for(int i=0;i<SurvivalInventory::Slots;++i)if(SurvivalInventory::Harness(Pack.Get(i).Type))return true;
        for(int i=0;i<6;++i)if(SurvivalInventory::Harness(Gear.Get(i)))return true;
        for(int i=SurvivalEquipment::HarnessRecipe;i<SurvivalEquipment::Recipes;++i)if(Story.Learned[i])return true;
        return false;
    }
    static bool UsesShield(const Model& Pack,const SurvivalEquipment::Outfit& Gear){
        for(int i=0;i<SurvivalInventory::Slots;++i)if(SurvivalInventory::LocalShield(Pack.Get(i).Type))return true;
        return SurvivalInventory::LocalShield(Gear.Get(int(SurvivalEquipment::Slot::Shield)));
    }
    static bool UsesChain(const Model& Pack,const SurvivalEquipment::Outfit& Gear,const SurvivalStory::Model& Story){
        if(Pack.Count(Item::WarChain) || Story.Learned[SurvivalEquipment::ChainRecipe])return true;
        for(int i=0;i<SurvivalEquipment::Slots;++i)if(Gear.Get(i)==Item::WarChain)return true;
        return false;
    }
    /** Retain slot order, learned recipes, equipped gear and appearance. */
    static void Player(Stream& S,Model& Pack,SurvivalEquipment::Outfit& Gear,
                       SurvivalStory::Model& Story,SurvivalAvatar::Profile& Look,int MaxStage=SurvivalStory::LastStage,int MaxItem=45) {
        for(auto& Stack:Pack.Data){
            S.Field(Stack.Type,0,MaxItem); S.Field(Stack.Count,0,SurvivalInventory::StackLimit);
            if(Stack.Type==Item::Fists)S.Good=false;
            if((Stack.Type==Item::None)!=(Stack.Count==0)) S.Good=false;
        }
        if(Pack.Weight()>SurvivalInventory::CapacityGrams) S.Good=false;
        int Index=0;
        for(auto& I:Gear.Worn){
            S.Field(I,0,MaxItem);
            if(I!=Item::None && !SurvivalEquipment::CanEquipInSlot(I,static_cast<SurvivalEquipment::Slot>(Index))) S.Good=false;
            ++Index;
        }
        S.Field(Gear.StarterGranted,0,1);
        if(MaxItem>=285){S.Field(Gear.Fabric,0,10);S.Field(Gear.Trim,0,10);}
        else if(S.Reading){Gear.Fabric=0;Gear.Trim=0;}
        S.Field(Story.CurrentMode,1,2); S.Field(Story.Step,0,MaxStage);
        // Preserve the exact layout of old checkpoints and network profiles.
        for(int I=0;I<SurvivalEquipment::ChainRecipe;++I)S.Field(Story.Learned[I],0,1);
        if(MaxItem>=76)S.Field(Story.Learned[SurvivalEquipment::ChainRecipe],0,1);
        else if(S.Reading)Story.Learned[SurvivalEquipment::ChainRecipe]=false;
        for(int i=SurvivalEquipment::HarnessRecipe;i<SurvivalEquipment::Recipes;++i){
            if(MaxItem>=105)S.Field(Story.Learned[i],0,1);
            else if(S.Reading)Story.Learned[i]=false;
        }
        // Later milestones cannot be restored without the required recipe knowledge.
        if(Story.Step>=SurvivalStory::Stage::CraftHammer && !Story.Learned[SurvivalStory::HammerRecipe]) S.Good=false;
        for(int I=0;I<SurvivalAvatar::Count;++I) S.Field(Look.Value[I],0,SurvivalAvatar::Options[I]-1);
    }
    /** Preserve pending loot and regrowth clocks to millisecond precision. */
    static void Resource(Stream& S,SurvivalHarvest::Node& N){
        S.Field(N.Type,0,3); S.Field(N.State,0,4); S.Field(N.Remaining,0,3); S.Field(N.Loot,0,9);
        int Time=static_cast<int>(N.Timer*1000+.5);
        S.Field(Time,0,101000);
        if(S.Reading) N.Timer=Time*.001;
    }
};
}

namespace DzWorld {
constexpr int Limit=240000;
enum class Action { Deposit, Withdraw, DrawWater, Mill, Cook, Sow, Irrigate, Harvest, Poultry, Recruit, Assign, Sell, Buy, Count };
/** Station counts are derived from actual buildings, never trusted from disk. */
struct Sites {
    int Count[static_cast<int>(Piece::Count)]{};
    /** Safely record a placed object. */
    void Add(Piece P){if(P>=Piece::Floor && P<Piece::Count) ++Count[static_cast<int>(P)];}
    /** Number of active instances. */
    int operator[](Piece P) const {return Count[static_cast<int>(P)];}
};
/** One common warehouse, one active field and two bounded production queues per settlement. */
struct Town {
    int Stock[35]{};
    int MillJobs=0,MillTime=0,Boards=0,Meals=0;
    SurvivalFire::Campfire Fire;
    SurvivalFire::Climate Sky;
    /** Preserve fractional humidity, remaining fuel, temperature and cooking progress. */
    void SaveFire(Stream& S){
        S.Field(Fire.Stock,0,8);S.Field(Fire.Cooking,0,1);
        for(double* Value:{&Fire.Wetness,&Fire.Heat,&Fire.Remaining,&Fire.Progress}){
            int Units=static_cast<int>(*Value*1000+.5);
            S.Field(Units,0,Value==&Fire.Progress?20000:Value==&Fire.Remaining?120000:100000);
            if(S.Reading) *Value=Units*.001;
        }
    }
    int Crop=0,Age=0,Water=0,Hens=0,EggTime=0,Eggs=0;
    int Training=0,Workers=0,Role=0,WorkTime=0,Coins=0;
    /** Compute stored mass, including internal workshop products. */
    int Mass() const {
        int Total=Boards*500+Eggs*60;
        for(int I=1;I<=34;++I) Total+=Stock[I]*SurvivalInventory::UnitGrams(static_cast<Item>(I));
        return Total;
    }
    /** Persist only bounded counters. */
    void Save(Stream& S){
        for(int& N:Stock) S.Field(N,0,5000);
        S.Field(MillJobs,0,8); S.Field(MillTime,0,12); S.Field(Boards,0,480);
        S.Field(Meals,0,8); SaveFire(S); S.Field(Crop,0,3);
        S.Field(Age,0,32); S.Field(Water,0,60); S.Field(Hens,0,16);
        S.Field(EggTime,0,30); S.Field(Eggs,0,4000); S.Field(Training,0,30);
        S.Field(Workers,0,32); S.Field(Role,0,2); S.Field(WorkTime,0,20); S.Field(Coins,0,1000000);
        if(Stock[0] || Mass()>Limit) S.Good=false;
    }
    /** One-item transactions cannot lose items on an overflow. */
    bool Transfer(Model& Pack,int Id,bool Putting){
        if(Id<1 || Id>34) return false;
        const auto Type=static_cast<Item>(Id);
        if(Putting){
            if(Stock[Id]>=5000 || Mass()+SurvivalInventory::UnitGrams(Type)>Limit || !Pack.RemoveType(Type,1)) return false;
            ++Stock[Id];
        } else {
            if(!Stock[Id] || Pack.Add(Type,1)!=1) return false;
            --Stock[Id];
        }
        return true;
    }
    /** Crop recipes use the original growth times and harvest quantities. */
    bool Farm(Action A,int Seed){
        constexpr int Yield[]={0,7,6,8};
        if(A==Action::Sow && !Crop && Seed>=1 && Seed<=3 && Stock[1]){
            --Stock[1];Crop=Seed;Age=Water=0;return true;
        }
        if(A==Action::Irrigate && Crop && Water<45 && Stock[2]){
            --Stock[2];Water+=16;return true;
        }
        if(A==Action::Harvest && Ready() && Mass()+250*Yield[Crop]<=Limit){
            Stock[1]+=Yield[Crop];Crop=Age=Water=0;return true;
        }
        return false;
    }
    /** Compare irrigated growth seconds with the selected crop. */
    bool Ready() const {constexpr int Seconds[]={0,28,32,29};return Crop && Age>=Seconds[Crop];}
    /** Debit inputs exactly once at enqueue time. */
    bool Produce(Action A,const Sites& B){
        if(A==Action::Mill && B[Piece::Workshop] && MillJobs<8 && Stock[3]){
            --Stock[3];++MillJobs;return true;
        }
        if(A==Action::Cook && B[Piece::Hearth] && Meals<8 && Eggs){
            --Eggs;++Meals;return true;
        }
        if(A==Action::Poultry && Hens<16 && Hens<4*B[Piece::Pen] && Stock[1]>=2){
            Stock[1]-=2;++Hens;return true;
        }
        return false;
    }
    /** Pay training and trade prices only when the corresponding station exists. */
    bool Village(Action A,const Sites& B){
        if(A==Action::Recruit && !Training && Workers<32 && Workers<B[Piece::Bed] && Stock[1]>=4){
            Stock[1]-=4;Training=30;return true;
        }
        if(A==Action::Assign && Workers){Role=(Role+1)%3;WorkTime=0;return true;}
        if(!B[Piece::Market]) return false;
        if(A==Action::Sell && Boards && Coins<=999998){--Boards;Coins+=2;return true;}
        if(A==Action::Buy && Coins>=3 && Mass()+250<=Limit){Coins-=3;++Stock[1];return true;}
        return false;
    }
    /** Apply one server-validated request against the current stock. */
    bool Apply(Action A,int Id,Model& Pack,const Sites& B){
        if(!B[Piece::Storage]) return false;
        if(A==Action::Deposit || A==Action::Withdraw) return Transfer(Pack,Id,A==Action::Deposit);
        if(A==Action::DrawWater && B[Piece::Well] && Mass()+500<=Limit){++Stock[2];return true;}
        if(A>=Action::Sow && A<=Action::Harvest) return B[Piece::Field] && Farm(A,Id);
        return Produce(A,B) || Village(A,B);
    }
    /** Observe world facts from paid station counts and actually trained residents. */
    bool ObserveStory(SurvivalStory::Model& Story,const Sites& B) const {
        return Story.ObserveTown({B[Piece::Storage]>0,B[Piece::Bed]>0,
            Workers>0 && B[Piece::Bed]>0,B[Piece::Market]>0});
    }
    /** Apply a real transaction exactly once and then credit only its initiating player. */
    bool ApplyForStory(Action A,int Id,Model& Pack,const Sites& B,SurvivalStory::Model& Story) {
        if(!Apply(A,Id,Pack,B)) return false;
        using SurvivalStory::TownEvent;
        if(A==Action::Deposit && Id==static_cast<int>(Item::Wood)) Story.TownAction(TownEvent::WoodDeposited,Coins);
        else if(A==Action::Mill) Story.TownAction(TownEvent::BoardsQueued,Coins);
        else if(A==Action::Assign && B[Piece::Bed]>0 && Workers>0 &&
            ((Role==1 && B[Piece::Well]>0) || (Role==2 && B[Piece::Field]>0)))
            Story.TownAction(TownEvent::ResidentAssigned,Coins);
        else if(A==Action::Sell) Story.TownAction(TownEvent::Sale,Coins);
        else if(A==Action::Buy) Story.TownAction(TownEvent::Purchase,Coins);
        // Pre-collected ore and ore withdrawn from the shared warehouse are valid current holdings.
        if(Story.GetStage()==SurvivalStory::Stage::ExpeditionOre) Story.ObserveGathering(Pack);
        return true;
    }
    /** Stage one paid egg and one log, then deliver only complete pairs of portions. */
    void Cook(){
        if(Meals && !Fire.Read().HasEgg) Fire.Roast(Meals);
        auto Current=Fire.Read();
        if(Current.HasEgg && Current.Cooked<20 && Current.Seconds==0){
            if(!Current.Logs && Stock[3]){
                Model Fuel;Fuel.Add(Item::Wood,1);
                if(Fire.Feed(Fuel,Sky)) --Stock[3];
            }
            Fire.Light(Sky);
        }
        Fire.Exposure(Sky,1.);
        Fire.Burn(Sky,1.);
        Model Dish;
        if(Mass()+500<=Limit && Fire.Collect(Dish)) Stock[1]+=Dish.Count(Item::Food);
    }
    /** Pause jobs when stations are missing or output cannot fit. */
    void Jobs(const Sites& B){
        if(MillJobs && B[Piece::Workshop] && Mass()+1000<=Limit && ++MillTime>=12){
            MillTime=0;--MillJobs;Boards+=2;
        }
        if(B[Piece::Hearth]) Cook();
        const int Capacity=4*B[Piece::Pen];
        const int ActiveHens=Hens<Capacity?Hens:Capacity;
        if(ActiveHens>0 && Stock[1] && Eggs<=4000-ActiveHens && Mass()+60*ActiveHens-250<=Limit && ++EggTime>=30){
            EggTime=0;--Stock[1];Eggs+=ActiveHens;
        }
    }
    /** Advance one simulation second. Idle, water collection and farming are shared priorities. */
    void Tick(const Sites& B,bool Rain){
        if(!B[Piece::Storage]) return;
        Jobs(B);
        if(Training && Workers<B[Piece::Bed] && --Training==0) ++Workers;
        // Only housed workers can operate; additional workers shorten the shared work cycle.
        const int ActiveWorkers=Workers<B[Piece::Bed]?Workers:B[Piece::Bed];
        if(ActiveWorkers>0 && Role) WorkTime+=ActiveWorkers;
        while(WorkTime>=20 && ActiveWorkers>0 && Role){
            WorkTime-=20;
            if(Role==1 && B[Piece::Well] && Mass()+500<=Limit) ++Stock[2];
            if(Role==2 && B[Piece::Field]) Farm(Ready()?Action::Harvest:Crop?Action::Irrigate:Action::Sow,1);
        }
        if(Crop && B[Piece::Field] && !Ready() && (Water || Rain)){++Age;if(!Rain)--Water;}
    }
};
}

namespace DzWorld {
/** Centimetres relative to the map origin and yaw in degrees. */
struct Pose {
    int X=0,Y=0,Z=0,Yaw=0;
    /** Reject invalid world extents. */
    void Save(Stream& S){
        for(int* P:{&X,&Y,&Z}) S.Field(*P,-10000000,10000000);
        S.Field(Yaw,-360,360);
    }
};
/** Movable drops, player construction or a resource lifecycle. */
struct Record {
    Pose At;
    int Type=0,Amount=0,Wear=0;
    bool Lit=false;
    int Profile=0;
    SurvivalHarvest::Node Node{};
    /** The containing list determines which payload is permitted. */
    void Save(Stream& S,int Group,int Version){
        At.Save(S);
        if(Group==0){
            S.Field(Type,0,SurvivalBuild::Stride*SurvivalBuild::Finishes-1);
            if(!S.Good || !SurvivalBuild::ValidCode(Type)){S.Good=false;return;}
            if(Version>=4){
                const int MaxHP=SurvivalBuild::Strength(Piece(Type%SurvivalBuild::Stride),Type/SurvivalBuild::Stride);
                S.Field(Wear,0,MaxHP-1);
            }else Wear=0;
            if(Piece(Type%SurvivalBuild::Stride)==Piece::Candelabra && Version>=4) S.Field(Lit,0,1);
            else Lit=false;
            if(Version>=5){
                S.Field(Profile,0,int(House50::Last)-1);
                if(!House50::Allowed(Piece(Type%SurvivalBuild::Stride),Profile)) S.Good=false;
            }else Profile=0;
        }
        else if(Group==1){S.Field(Type,1,45);S.Field(Amount,1,100000);}
        else Codec::Resource(S,Node);
    }
};
/** Versioned solo checkpoint; decode into a temporary object before applying. */
struct Snapshot {
    Model Pack;
    SurvivalEquipment::Outfit Gear;
    SurvivalStory::Model Story;
    DzHero::Progress Hero;
    FMiraState Mira; bool WithMira=false;
    DzLoot::Bag Goods;
    DzExpedition::Chart Exploration;
    SurvivalAvatar::Profile Look;
    Pose Player;
    int Bars[4]{},Seconds=0;
    Town Village;
    bool BuilderKit=false;
    std::vector<Record> Objects[3];
    /** Reject wrong versions, unbounded allocations, truncation and trailing data. */
    bool Save(Stream& S,bool MiraSlot=false){
        // Versions 1 and 2 retain identical layouts; v3 extends valid stage IDs only.
        // v4 persists damage per building. All earlier records are pristine.
        int Version=Exploration.known?11:(Goods.empty()?9:10);
        if(!S.Reading){
            for(int i=0;i<SurvivalInventory::Slots;++i)if(SurvivalInventory::Grade(Pack.Get(i).Type)>=0)Version=12;
            for(int i=0;i<SurvivalEquipment::Slots;++i)if(SurvivalInventory::Grade(Gear.Get(i))>=0)Version=12;
        }
        if(!S.Reading){
            for(int i=0;i<SurvivalInventory::Slots;++i)if(SurvivalInventory::LocalBow(Pack.Get(i).Type))Version=13;
            for(int i=0;i<SurvivalEquipment::Slots;++i)if(SurvivalInventory::LocalBow(Gear.Get(i)))Version=13;
        }
        if(!S.Reading && Codec::UsesChain(Pack,Gear,Story))Version=14;
        if(!S.Reading && Codec::UsesShield(Pack,Gear))Version=15;
        if(!S.Reading && Codec::UsesHarness(Pack,Gear,Story))Version=16;
        if(!S.Reading && Codec::UsesRegional(Pack,Gear))Version=17;
        if(!S.Reading && Gear.ArmourCut)Version=18;
        if(!S.Reading && WithMira)Version=46;
        S.Field(Version,1,46);
        // Versions 12-18 overlap native slots. Only Mira 12-15 predate the chart.
        const bool OldCampaign=S.Reading&&MiraSlot&&Version>=12&&Version<=15;
        WithMira=Version>=19||(S.Reading&&MiraSlot&&Version>=12);
        if(WithMira)Mira.Save(S,Version);
        else if(S.Reading)Mira=FMiraState{};
        if(OldCampaign)Version=10;
        if(Version>=4) S.Field(BuilderKit,0,1);
        else BuilderKit=true;
        const bool Regional=Version>=46||(!WithMira&&Version>=17);
        const int ItemLimit=Regional?285:(Version>=42||(!WithMira&&Version==16))?105:Version>=15?87:Version>=14?76:Version>=13?75:Version>=12?65:45;
        Codec::Player(S,Pack,Gear,Story,Look,SurvivalStory::StageLimit(Version>=4?3:Version),ItemLimit);
        if(Version>=46||(!WithMira&&Version==18))S.Field(Gear.ArmourCut,0,4);
        else if(S.Reading)Gear.ArmourCut=0;
        Player.Save(S);
        for(int& Value:Bars) S.Field(Value,0,100000);
        S.Field(Seconds,0,1000000000);
        Village.Save(S);
        for(int Group=0;Group<3;++Group){
            auto& List=Objects[Group];
            int N=static_cast<int>(List.size());
            S.Field(N,0,4096);
            if(!S.Good) return false;
            if(S.Reading) List.resize(N);
            for(auto& Obj:List) Obj.Save(S,Group,Version);
        }
        // Older versions have no training data. Reset even when reusing the destination.
        if(Version>=6) Hero.Transfer(S,Version);
        else Hero=DzHero::Progress{};
        if(Version>=10)Goods.transfer(S);
        else Goods=DzLoot::Bag{};
        if(Version>=11)Exploration.transfer(S);
        else Exploration=DzExpedition::Chart{};
        return S.Good && (!S.Reading || S.Offset==S.Words.size());
    }
};
}
