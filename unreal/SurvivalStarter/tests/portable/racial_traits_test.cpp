#include "SurvivalAncestry.h"
#include <cassert>
using namespace SurvivalAvatar;
int main(){
    RacialPower power;
    assert(!power.trigger(1,100) && !power.trigger(1,0));
    assert(power.trigger(1,70) && power.at(1).healing==25 && power.at(2).regen==1.15f);
    power.select(Ancestry::Orc);
    assert(!power.trigger(45,70) && power.trigger(46,70));
    assert(power.at(53).damage==.44f && power.at(54).damage==.88f);
    power.select(Ancestry::Elf);
    assert(power.trigger(91,70) && power.at(92).pace==1.30f && power.at(99).sprint==1.08f);
    power.select(Ancestry::Gnome);
    assert(power.at(93).sprintCost==1.f && !power.trigger(93,70));
    assert(power.trigger(136,70) && power.at(140).sprintCost==0.f && power.at(144).sprintCost==1.f);
    assert(power.at(140).energy==60 && power.at(140).sneak==1.25f);
}
