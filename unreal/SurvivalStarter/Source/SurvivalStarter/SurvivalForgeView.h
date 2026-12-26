#pragma once
#include "CoreMinimal.h"
#include "SurvivalInventoryModel.h"
#include "SurvivalAvatarModel.h"
class UProceduralMeshComponent;
namespace DzForge {
void Weapon(UProceduralMeshComponent& Surface,int Section,SurvivalInventory::Item Gear,FVector Offset=FVector::ZeroVector,double Scale=1.);
void Armour(UProceduralMeshComponent& Surface,int Section,SurvivalInventory::Item Gear,const SurvivalAvatar::Profile& Style);
}
