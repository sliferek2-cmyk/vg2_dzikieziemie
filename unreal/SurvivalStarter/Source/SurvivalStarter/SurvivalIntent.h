#pragma once
#include "SurvivalWorldModel.h"
namespace DzWorld {
/** Stable command numbers carry decisions only, never inventory quantities or coordinates. */
enum class Intent { Use, Equip, Remove, Move, Split, Merge, Drop, Learn, Craft, Interact, Swing, Build, Demolish };
/** Reject out-of-range arguments before invoking a server gameplay method. */
inline bool Allowed(Intent Op,int A,int B){
    const bool Slot=A>=0 && A<SurvivalInventory::Slots;
    switch(Op){
        case Intent::Use:case Intent::Drop:return Slot && (B==0 || B==1);
        case Intent::Equip:return Slot && B>=0 && B<SurvivalEquipment::Slots;
        case Intent::Remove:return A>=0 && A<SurvivalEquipment::Slots;
        case Intent::Move:return Slot && B>=0 && B<SurvivalInventory::Slots;
        case Intent::Split:return Slot;
        case Intent::Learn:case Intent::Craft:return A>=0 && A<SurvivalEquipment::Recipes && (B==1 || B==5);
        case Intent::Swing:return A>=0 && A<=3;
        case Intent::Build:return A>=0 && A<static_cast<int>(Piece::Count) && B>=0 && B<4;
        case Intent::Merge:case Intent::Interact:case Intent::Demolish:return true;
        default:return false;
    }
}
}
