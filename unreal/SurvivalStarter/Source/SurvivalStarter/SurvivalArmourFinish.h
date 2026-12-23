#pragma once
#include "SurvivalArmourCuts.h"
#include "Materials/MaterialInterface.h"

/** Resolve the finish only during section creation, including reserve and loot swaps. */
inline UMaterialInterface* ResolveDZFinish(SurvivalInventory::Item Gear)
{
    const int Index=SurvivalInventory::Alloy(Gear);
    if(Index<0 || Index>2)return nullptr;
    static const TCHAR* Paths[]={
        TEXT("/Game/SurvivalArt/Materials/M_DZPatinaIron.M_DZPatinaIron"),
        TEXT("/Game/SurvivalArt/Materials/M_DZPatinaHide.M_DZPatinaHide"),
        TEXT("/Game/SurvivalArt/Materials/M_DZPatinaBronze.M_DZPatinaBronze")};
    auto* Result=LoadObject<UMaterialInterface>(nullptr,Paths[Index]);
    UE_LOG(LogTemp,Display,TEXT("Armour finish item=%d material=%s"),int(Gear),*GetNameSafe(Result));
    return Result;
}
