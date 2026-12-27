#pragma once
#include "SurvivalLocalLoot.h"
#include "SurvivalInventoryModel.h"
#include "SurvivalValleyModel.h"

namespace DzExpedition {
using SurvivalInventory::Item;
constexpr int ShieldRecipe=7,Recipes=8,RowHeight=46;
// Products use the regular backpack, equipment slots, wear and combat routines.
constexpr Item Products[DzHabitat::Count][Recipes]={
    {Item::HuntingBow,Item::OrcHide2,Item::StoneAxe,Item::OrcBronze3,SurvivalInventory::WeaponAt(2),SurvivalInventory::MailAt(2),SurvivalInventory::BowAt(2),SurvivalInventory::ShieldAt(2)},
    {Item::StoneSpear,Item::OrcHide3,Item::Torch,Item::OrcIron3,SurvivalInventory::WeaponAt(4),SurvivalInventory::MailAt(4),SurvivalInventory::BowAt(4),SurvivalInventory::ShieldAt(4)},
    {Item::BattleAxe,Item::OrcIron2,Item::StoneHammer,Item::OrcIron3,SurvivalInventory::WeaponAt(6),SurvivalInventory::MailAt(6),SurvivalInventory::BowAt(6),SurvivalInventory::ShieldAt(6)},
    {Item::StoneMace,Item::OrcBronze3,Item::WoodenShield,Item::OrcIron3,SurvivalInventory::WeaponAt(8),SurvivalInventory::MailAt(8),SurvivalInventory::BowAt(8),SurvivalInventory::ShieldAt(8)},
    {Item::StoneKnife,Item::OrcHide1,Item::Rope,Item::OrcHide3,SurvivalInventory::WeaponAt(0),SurvivalInventory::MailAt(0),SurvivalInventory::BowAt(0),SurvivalInventory::ShieldAt(0)},
    {Item::WoodenSword,Item::OrcHide1,Item::StonePickaxe,Item::HuntingBow,SurvivalInventory::WeaponAt(1),SurvivalInventory::MailAt(1),SurvivalInventory::BowAt(1),SurvivalInventory::ShieldAt(1)},
    {Item::Sling,Item::OrcBronze2,Item::WoodenShovel,Item::BattleAxe,SurvivalInventory::WeaponAt(3),SurvivalInventory::MailAt(3),SurvivalInventory::BowAt(3),SurvivalInventory::ShieldAt(3)},
    {Item::WoodenStaff,Item::OrcBronze1,Item::WoodenHoe,Item::OrcHide3,SurvivalInventory::WeaponAt(5),SurvivalInventory::MailAt(5),SurvivalInventory::BowAt(5),SurvivalInventory::ShieldAt(5)},
    {Item::StoneSpear,Item::OrcIron3,Item::WovenHood,Item::HuntingBow,SurvivalInventory::WeaponAt(7),SurvivalInventory::MailAt(7),SurvivalInventory::BowAt(7),SurvivalInventory::ShieldAt(7)},
    {Item::BattleAxe,Item::OrcIron3,Item::Gloves,Item::OrcBronze3,SurvivalInventory::WeaponAt(9),SurvivalInventory::MailAt(9),SurvivalInventory::BowAt(9),SurvivalInventory::ShieldAt(9)}
};
constexpr int Cost[Recipes][6]={{2,1,0,1,0,0},{1,2,0,1,1,0},{1,1,1,0,0,0},{2,2,1,0,1,1},{3,2,1,2,1,0},{2,3,2,3,1,0},{3,3,2,2,1,0},{3,2,1,3,1,0}};
enum class Result {Missing,Full,Done};
inline bool ready(const DzLoot::Bag& bag,int k,int r){
    if(k<0 || k>=DzHabitat::Count || r<0 || r>=Recipes)return false;
    for(int i=0;i<6;++i)if(bag.stock[k][i]<Cost[r][i])return false;
    return true;
}
template<class Give> Result make(DzLoot::Bag& bag,int k,int r,Give give){
    if(!ready(bag,k,r))return Result::Missing;
    if(!give(Products[k][r]))return Result::Full;
    for(int i=0;i<6;++i)bag.stock[k][i]-=Cost[r][i];
    return Result::Done;
}
// Workshop tab. All six columns belong to the selected habitat, never its difficulty index.
struct Pattern {
    Item output=Item::None;
    int cost[6]{};
    bool available(const DzLoot::Bag& bag,int site)const{
        if(site<0 || site>=DzHabitat::Count || output==Item::None ||
            SurvivalInventory::HarnessRank(output)!=DzHabitat::Rank(site))return false;
        for(int i=0;i<6;++i)if(bag.stock[site][i]<cost[i])return false;
        return true;
    }
};
constexpr Pattern pattern(int site,int kind,int part){
    const int rank=DzHabitat::Rank(site);
    const auto item=SurvivalInventory::RegionalPart(rank,kind,part);
    if(item==Item::None)return {};
    constexpr int size[]={2,4,3,2,1,3};
    return {item,{size[part]+rank/3,1+kind+(part==5),1+rank/4,
        1+kind+(part==1),int(part==0 || kind==2)+rank/5,int(part==1 && rank>=4)}};
}
template<class Give> Result sew(DzLoot::Bag& bag,int site,int kind,int part,Give give){
    const auto plan=pattern(site,kind,part);
    if(!plan.available(bag,site))return Result::Missing;
    if(!give(plan.output))return Result::Full;
    for(int i=0;i<6;++i)bag.stock[site][i]-=plan.cost[i];
    return Result::Done;
}
// Combine the local textile/hide ledger with metal and cord from the backpack.
struct SmithPlan {
    Pattern local;
    int site=-1;
    Item material=Item::None;
    int units=0,gold=0;
    bool readyFor(const DzLoot::Bag& bag,const SurvivalInventory::Model& pack)const{
        return local.available(bag,site) && pack.Count(material)>=units && pack.Count(Item::Gold)>=gold;
    }
};
constexpr SmithPlan smith(int suit,int part){
    const Item out=SurvivalInventory::HistoricalPart(suit,part);
    if(out==Item::None)return {};
    constexpr int need[]={2,4,3,2,1,2};
    const int bulk=need[part],site=DzHabitat::Order[SurvivalInventory::HouseRank(suit)];
    if(suit>=6){
        const bool textile=suit<8 || part==5;
        const Item mat=textile?Item::Rope:suit==9?Item::CopperOre:Item::IronOre;
        return {{out,{bulk,1,int(suit==6 || suit==9),suit==7?bulk:1,int(suit>=10),0}},site,
            mat,textile?1+int(part==5):bulk+int(suit>=10),suit==11?1+int(part==1):0};
    }
    return {{out,{bulk+(suit==0?2:0),1,0,suit==0?0:suit==1?bulk:1,0,0}},site,
        suit<2 || part==5?Item::Rope:suit==2?Item::CopperOre:Item::IronOre,
        part==5?2:suit<2?1:bulk+(suit>=4),suit==5?(part==1?2:1):0};
}
inline Result forge(DzLoot::Bag& bag,SurvivalInventory::Model& pack,int suit,int part){
    const auto plan=smith(suit,part);
    if(!plan.readyFor(bag,pack))return Result::Missing;
    auto next=pack;
    if(!next.RemoveType(plan.material,plan.units) || (plan.gold && !next.RemoveType(Item::Gold,plan.gold)))return Result::Missing;
    if(next.Add(plan.local.output,1)!=1)return Result::Full;
    pack=next;
    for(int i=0;i<6;++i)bag.stock[plan.site][i]-=plan.local.cost[i];
    return Result::Done;
}
// World offsets in cm. North points up. Store 16 discovery flags per bounded save word.
struct Chart {
    static constexpr int Side=256,Radius=23;
    unsigned short bits[Side*Side/16]{};
    int known=0;
    static int pixel(double d){return std::clamp(int((d+50000.)*Side/100000.),0,Side-1);}
    bool seen(int x,int y)const{
        if(x<0 || x>=Side || y<0 || y>=Side)return false;
        int n=y*Side+x;
        return (bits[n/16]&(1u<<(n%16)))!=0;
    }
    bool visible(double north,double east)const{return seen(pixel(east),pixel(-north));}
    void explore(double north,double east){
        if(!DzValley::Inside(north,east))return;
        int u=pixel(east),v=pixel(-north);
        for(int y=std::max(0,v-Radius);y<=std::min(Side-1,v+Radius);++y)
            for(int x=std::max(0,u-Radius);x<=std::min(Side-1,u+Radius);++x){
                if((x-u)*(x-u)+(y-v)*(y-v)>Radius*Radius || seen(x,y))continue;
                int n=y*Side+x;bits[n/16]|=1u<<(n%16);++known;
            }
    }
    template<class Archive> void transfer(Archive& s){
        known=0;
        for(auto& word:bits){
            s.Field(word,0,65535);
            for(unsigned n=word;n;n&=n-1)++known;
        }
    }
};
}
