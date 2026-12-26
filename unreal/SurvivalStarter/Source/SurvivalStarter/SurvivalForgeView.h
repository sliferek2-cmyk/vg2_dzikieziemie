#pragma once
#include "CoreMinimal.h"
#include "SurvivalInventoryModel.h"
#include "SurvivalAvatarModel.h"
class UProceduralMeshComponent;
namespace DzForge {
void ChainMesh(UProceduralMeshComponent& Surface,double Load,double Hit,double Follow);
enum class ArchPart { Bow, Strung, Case, Shaft };
void Archery(UProceduralMeshComponent& Surface,int Section,int Rank,ArchPart Part);
FVector BowTip(int Rank,bool Upper);
void Weapon(UProceduralMeshComponent& Surface,int Section,SurvivalInventory::Item Gear,FVector Offset=FVector::ZeroVector,double Scale=1.);
void Shield(UProceduralMeshComponent& Surface,int Section,SurvivalInventory::Item Gear,FVector Offset=FVector::ZeroVector,double Scale=1.);
void Armour(UProceduralMeshComponent& Surface,int Section,SurvivalInventory::Item Gear,const SurvivalAvatar::Profile& Style);
}
