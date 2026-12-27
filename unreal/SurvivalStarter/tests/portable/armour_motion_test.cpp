#include "SurvivalMotion.h"
#include "SurvivalEquipmentModel.h"
#include <cassert>
int main(){
    namespace I=SurvivalInventory;
    namespace E=SurvivalEquipment;
    for(int fps:{30,60,120}){
        double lastSpan=999,lastDepth=0,lastArm=2;
        for(int k=0;k<3;++k){
            E::Outfit gear;
            I::Model pack;
            for(int p=0;p<6;++p){
                const auto t=I::RegionalPart(9,k,p);
                assert(pack.Add(t,1)==1 && gear.EquipTo(pack,0,E::Slot(p)));
            }
            assert(gear.ArmourGrams()==4000*(k+1));
            assert(pack.Add(I::Item::WoodenShield,1)==1 && gear.EquipTo(pack,0,E::Slot::Shield));
            assert(gear.ArmourGrams()==4000*(k+1));
            DzMotion::Motion g;
            const double dt=1./fps;
            for(int t=0;t<3*fps;++t){
                g.armour(dt,gear.ArmourGrams(),1500*(k+1),350*(k+1));
                g.advance(dt,600,1,1,0,false,false,0,0);
                assert(g.foot(true).lift>=0 && g.foot(false).lift>=0);
            }
            assert(g.cycle<lastSpan && g.armFreedom()<lastArm);
            lastSpan=g.cycle;lastArm=g.armFreedom();
            g.flight(dt,true,-550);
            double depth=0;
            for(int i=0;i<fps;++i){
                g.flight(dt,false,0);
                depth=std::max(depth,g.landingDepth());
                g.advance(dt,0,1,0,0,false,true,1,1);
            }
            assert(depth>lastDepth && g.landingDepth()==0 && g.braceDepth()>0);
            lastDepth=depth;
            assert(gear.Unequip(pack,3));
            assert(gear.ArmourGrams()==3350*(k+1));
        }
    }
}
