#include "SurvivalArcheryModel.h"
#include "SurvivalArrowAnchor.h"
#include "SurvivalWorldModel.h"
#include "SurvivalCombatModel.h"
#include <cassert>
#include <set>
int main(){
    using namespace SurvivalInventory;
    using SurvivalEquipment::Slot;
    std::set<std::vector<double>> shapes;
    float damage=0,speed=0,cost=18,delay=.52f;
    for(int r=0;r<10;r++){
        for(auto mesh:{DzForge::bow(r,true),DzForge::quiver(r),DzForge::arrow(r)}){
            std::vector<double> points;
            for(auto& f:mesh.faces){
                for(auto v:{f.a,f.b,f.c}){
                    assert(std::isfinite(length(v)));
                    points.insert(points.end(),{v.x,v.y,v.z});
                }
            }
            assert(points.size()>900 && shapes.insert(points).second);
        }
        auto w=BowAt(r);
        assert(DzExpedition::Products[DzHabitat::Order[r]][6]==w);
        assert(KindOfWeapon(w)==WeaponKind::Ranged && DzCombat::Ammunition(w)==Item::Branch);
        auto s=DzCombat::Stats(w);
        assert(s.Damage>damage && s.Cost<cost && s.Recovery<delay && DzCombat::Speed(w,1)>speed);
        damage=s.Damage;cost=s.Cost;delay=s.Recovery;speed=DzCombat::Speed(w,1);
        assert(std::abs(DzCombat::Impact(w,1)-damage*(1.05f+.02f*r))<.001);
        assert(DzCombat::Impact(w,.99f)<damage);
        float energy=100;
        DzCombat::Action shot;
        assert(shot.Begin(w,energy));
        shot.Step(1.11f,w,true,true,energy);
        assert(shot.Step(.01f,w,false,true,energy)==DzCombat::Event::Fire && energy==100-cost);
        shot.Step(delay+.01f,w,false,true,energy);
        assert(shot.Begin(w,energy));
        assert(shot.Step(.5f,w,false,false,energy)==DzCombat::Event::None && energy==100-cost);
        DzWorld::Snapshot game;game.Story.Begin();
        assert(game.Pack.Add(w,1)==1 && game.Gear.EquipTo(game.Pack,0,Slot::BackupWeapon));
        DzWorld::Stream saved;assert(game.Save(saved) && saved.Words[0]==13);
        DzWorld::Snapshot loaded;saved.Reading=true;assert(loaded.Save(saved) && loaded.Gear.Get(11)==w);
        saved.Offset=0;saved.Words[0]=12;assert(!loaded.Save(saved));
    }
    DzArrow::Anchor hit;
    for(double x:{20.,4.,11.})hit.test(0,1,2,{x,0,0},{x,4,0},{x,0,4},{0,1,2},{1,0,0});
    assert(hit.a==0 && hit.depth==4.);
    auto moved=hit.position({3,0,0},{3,8,0},{3,0,6});
    assert(moved.x==3 && moved.y==2 && moved.z==3);
}
