#include "SurvivalOrcVoice.h"
#include "SurvivalOrcArmour.h"
#include "SurvivalWorldModel.h"
#include "SurvivalOrcFaces.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <cstdio>
using SurvivalInventory::Item;
/** Check the item boundaries, initial kits, breakage and reserve transfer without duplication. */
static void wear(){
    DzKit::Loadout kit;
    kit.equip(3);assert(kit.worn==Item::None);
    for(int id=36;id<=46;id++){
        auto item=Item(id);
        const bool valid=id>36 && id<46;
        assert(SurvivalInventory::OrcGear(item)==valid);
        assert((SurvivalInventory::Alloy(item)>=0)==valid);
        assert((SurvivalInventory::Plates(item)>0)==valid);
        if(valid){
            assert(SurvivalEquipment::EquipmentSlot(item)==SurvivalEquipment::Slot::Chest);
            assert(SurvivalInventory::UnitGrams(item)>0);
        }
    }
    for(int i=0;i<3;i++){
        kit.equip(i);auto original=kit.worn;
        assert(kit.strike(0,2)==0 && kit.worn==original);
        assert(kit.strike(44,2)<44 && SurvivalInventory::Plates(kit.worn)==1);
        assert(DzKit::Sections::visible(kit.worn,0) && !DzKit::Sections::visible(kit.worn,1));
        assert(kit.strike(22,1)<22 && kit.worn==Item::None);
        assert(!kit.change(2,false) && !kit.change(.3f,true));
        assert(kit.change(.5f,true)==(i==1));
        assert(!kit.change(1,true) && kit.reserve==Item::None);
    }
}
/** Save and reload a dented item, swap it, exhaust it and test a rejected full-bag transaction. */
static void exchange(){
    SurvivalInventory::Model pack;SurvivalEquipment::Outfit gear;
    SurvivalStory::Model story;story.EnterSandbox();
    SurvivalAvatar::Profile look{};
    assert(pack.Add(Item::OrcIron3,1)==1 && gear.Equip(pack,0));
    assert(gear.Absorb(20)==15);
    assert(pack.Add(Item::OrcBronze1,1)==1 && gear.Equip(pack,0));
    assert(pack.Count(Item::OrcIron2)==1);
    DzWorld::Stream s;
    DzWorld::Codec::Player(s,pack,gear,story,look);
    assert(s.Good);s.Reading=true;
    pack={};gear={};
    DzWorld::Codec::Player(s,pack,gear,story,look);
    assert(s.Good && pack.Count(Item::OrcIron2)==1 && gear.Get(1)==Item::OrcBronze1);
    assert(gear.Absorb(20)==17 && gear.Get(1)==Item::None);
    assert(gear.Absorb(20)==20 && gear.Equip(pack,0));
    pack.Add(Item::Stone,20);
    assert(!gear.Unequip(pack,1) && gear.Get(1)==Item::OrcIron2);
}
/** Partition all source triangles, then validate the remaining head and three equipment buffers. */
static void sections(){
    using namespace DzKit;
    std::ifstream file("Content/IronOrc.dzb",std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});
    Bust body;assert(body.load(bytes.data(),bytes.size()));
    const auto total=body.faces.size();Sections layers;layers.separate(body);
    auto count=body.faces.size();
    assert(Sections::region({12,0,72})==0 && Sections::region({17,0,31})==1);
    assert(!body.samples.empty());
    for(const auto& part:layers.parts){
        assert(!part.samples.empty() && part.faces.size()%3==0);
        for(auto index:part.faces)assert(size_t(index)<part.samples.size());
        count+=part.faces.size();
        std::printf("section %zu triangles\n",part.faces.size()/3);
    }
    assert(count==total);
    for(int id=0;id<3;id++){
        auto head=body;
        auto tint=DzIron::sculpt(head,id);
        assert(tint.size()>10000);
    }
}
/** Entry point for the portable integration suite. */
int main(){wear();exchange();sections();
    DzVoice::Recorder r;
    auto metal=DzVoice::impact(0,false),hide=DzVoice::impact(1,false),shatter=DzVoice::impact(2,true);
    assert(metal!=hide && shatter.size()>metal.size());
    r.clash(3,metal);r.clash(3,shatter);
    auto audio=r.mix(24);
    assert(std::all_of(audio.begin(),audio.begin()+6*DzVoice::PerFrame,[](int i){return i==0;}));
    assert(*std::max_element(audio.begin(),audio.end())>2000);
}
