#include "SurvivalHumanoidMotion.h"
#include <cassert>
#include <iostream>
#include <limits>
#include <string>
/** Exercise all public motion selectors and monotonic authoritative contact mapping. */
int main() {
    using namespace SurvivalHumanoid;
    using Tool=SurvivalHarvest::Tool;using Item=SurvivalInventory::Item;
    for(int i=0;i<static_cast<int>(Clip::Count);++i) {
        const auto& s=Info(static_cast<Clip>(i));
        assert(s.Name && s.Frames>0);
        assert(s.Contact<0 || (s.Contact>0 && s.Contact<s.Frames && !s.Loop));
    }
    assert(std::string(Info(Clip::Count).Name)=="idle");
    assert(Locomotion(0,false,false,false)==Clip::Idle);
    assert(Locomotion(1,true,true,false)==Clip::CrouchIdle);
    assert(Locomotion(100,true,true,false)==Clip::CrouchWalk);
    assert(Locomotion(100,true,false,false)==Clip::Sprint);
    assert(Locomotion(420,false,false,false)==Clip::Run);
    assert(Locomotion(150,false,false,false)==Clip::Walk);
    assert(Locomotion(250,true,true,true)==Clip::Jump);
    assert(Locomotion(std::numeric_limits<double>::quiet_NaN(),false,false,false)==Clip::Idle);
    assert(Harvest(Tool::Hands)==Clip::Idle);
    assert(Harvest(Tool::Axe)==Clip::AxeRightLeft);
    assert(Harvest(Tool::Pickaxe)==Clip::PickDown);
    assert(Harvest(Tool::Hammer)==Clip::HammerDown);
    const Direction dirs[]={Direction::RightToLeft,Direction::LeftToRight,Direction::Up,Direction::Down};
    const Clip slashes[]={Clip::SlashRightLeft,Clip::SlashLeftRight,Clip::SlashUp,Clip::SlashDown};
    for(int i=0;i<4;++i){
        assert(Slash(dirs[i])==slashes[i]);
        assert(Action(Item::WoodenSword,dirs[i])==slashes[i]);
        assert(Action(Item::HuntingBow,dirs[i])==Clip::BowDraw);
        assert(Action(Item::StoneSpear,dirs[i])==Clip::Thrust);
        assert(Action(Item::Sling,dirs[i])==Clip::SlingCast);
    }
    assert(Action(Item::StoneAxe,Direction::Down)==Clip::ChopDown);
    assert(Action(Item::WoodenHoe,Direction::Up)==Clip::HoePull);
    assert(Action(Item::WoodenShovel,Direction::Down)==Clip::Shovel);
    assert(Action(Item::WoodenShield,Direction::Down)==Clip::ShieldBlock);
    assert(Action(Item::Food,Direction::Down)==Clip::Eat);
    assert(Action(Item::Water,Direction::Down)==Clip::Drink);
    assert(Action(Item::None,Direction::Down)==Clip::Idle);
    for(auto t:{Tool::Axe,Tool::Pickaxe,Tool::Hammer}) {
        SurvivalHarvest::StrokeClock stroke;
        stroke.Begin(t,3.);
        const auto& spec=Info(Harvest(t));
        const double hit=SurvivalHarvest::ContactTime(t);
        assert(std::abs(HarvestSample(stroke,3.+hit/2.)-hit/2.)<1e-9);
        assert(std::abs(HarvestSample(stroke,4.)-hit)<1e-9);
        assert(stroke.Pending);assert(stroke.Contact(4.));
        assert(HarvestSample(stroke,4.)==1.);
        assert(!stroke.Contact(4.));
        const double end=t==Tool::Hammer?.31:SurvivalHarvest::SwingSeconds;
        assert(std::abs(HarvestPosition(t,hit)-spec.Contact/30.)<1e-9);
        assert(std::abs(HarvestPosition(t,end)-spec.Frames/30.)<1e-9);
        assert(HarvestPosition(t,-10)==0);
        assert(HarvestPosition(t,std::numeric_limits<double>::quiet_NaN())==0);
        double prev=0;
        for(int i=0;i<=100;++i){
            const auto time=HarvestPosition(t,end*i/100);
            assert(time+1e-12>=prev);prev=time;
        }
    }
    std::cout<<"Humanoid motion selectors and exact contact mapping PASS\n";
    for(const auto& s:Specs)std::cout<<s.Name<<" "<<s.Frames<<" "<<s.Contact<<" "<<s.Loop<<"\n";
}
