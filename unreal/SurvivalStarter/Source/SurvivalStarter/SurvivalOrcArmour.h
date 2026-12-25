#pragma once
#include "SurvivalIronOrc.h"
#include "SurvivalInventoryModel.h"

/** Exchangeable chest gear independent of anatomy, AI and skeleton. */
namespace DzKit {
using SurvivalInventory::Item;
using DzRag::V;
using DzIron::Bust;
/** One outfit per actor, one reserve at most, no free repairs or repeated loot. */
struct Loadout {
    Item worn=Item::None,reserve=Item::None;
    float delay=0;
    /** Give each clan an initial set. The leather fighter carries a battered spare. */
    void equip(int rank){
        *this=Loadout{};
        if(rank>=0 && rank<3)worn=Item(39+3*rank);
        if(rank==1)reserve=Item::OrcIron1;
    }
    /** Apply durability only on contact, with a higher cost for heavy impacts. */
    float strike(float amount,int stress){
        const auto before=worn;
        const float left=SurvivalInventory::Dent(worn,amount,stress);
        if(before!=Item::None && worn==Item::None)delay=.72f;
        return left;
    }
    /** Use the spare only once and only while upright and free of an attack animation. */
    bool change(float dt,bool free){
        if(worn!=Item::None || reserve==Item::None || !free)return false;
        delay-=dt;
        if(delay>0)return false;
        std::swap(worn,reserve);return true;
    }
};
/** Split the textured source into head, chest, left and right shoulder without sharing buffers. */
struct Sections {
    Bust parts[3];
    /** Assign each triangle once, keeping the complete facial area and pointed ears. */
    static int region(V p){
        if(p.Z>=60.f && std::abs(p.Y)<14.6f)return 0;
        if(p.Z>=42.f && std::abs(p.Y)>15.f)return p.Y<0?2:3;
        return 1;
    }
    /** Preserve texture seam vertices, winding, normals and tangent handedness. */
    void separate(Bust& source){
        Bust head;
        for(auto& part:parts)part=Bust{};
        std::vector<int32_t> remap[4];
        for(auto& table:remap)table.assign(source.samples.size(),-1);
        using namespace DzRag;
        for(size_t i=0;i<source.faces.size();i+=3){
            V centre{};
            for(int j=0;j<3;j++)centre=centre+source.samples[source.faces[i+j]].p;
            const int slot=region(centre*(1.f/3));
            auto& dst=slot==0?head:parts[slot-1];
            for(int j=0;j<3;j++){
                const auto k=source.faces[i+j];auto& id=remap[slot][k];
                if(id<0){id=int32_t(dst.samples.size());dst.samples.push_back(source.samples[k]);}
                dst.faces.push_back(id);
            }
        }
        source=std::move(head);
    }
    /** A lost condition level removes a shoulder guard. Broken sets leave only clothing. */
    static bool visible(Item gear,int piece){
        return piece>=0 && piece<SurvivalInventory::Plates(gear);
    }
};
}
