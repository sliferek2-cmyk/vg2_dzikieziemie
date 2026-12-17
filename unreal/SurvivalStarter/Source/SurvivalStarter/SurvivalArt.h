#pragma once
#include "CoreMinimal.h"
#include "SurvivalEquipmentVisualModel.h"

class UMeshComponent;
class UMaterialInterface;
class UStaticMeshComponent;
class UStaticMesh;

/** Loads project-owned generated materials; missing art never prevents gameplay. */
namespace SurvivalArt
{
    /** Return the shared OBJ import basis correction for this forest. */
    FQuat GladeRotation();
    /** Bind a decorative mesh and its named surfaces if available. */
    bool ApplyGlade(UStaticMeshComponent& Mesh,const TCHAR* Name,const TCHAR* Surface);
    /** Resolve a source material from the isolated generated-content namespace. */
    UMaterialInterface* Find(const TCHAR* Name);
    /** Normalizes imported static equipment to a target size and places it around Center; returns false if missing. */
    bool ApplyEquipment(UStaticMeshComponent& Component,SurvivalInventory::Item Type,const FVector& Center,const FRotator& Pose,double SizeFactor=1.0,bool bHeld=false);
    /** Fit the camera hand to the shaft of an imported F3 tool. */
    bool FitGrip(UStaticMeshComponent& Hand,UStaticMeshComponent& Sleeve,const UStaticMeshComponent& Tool,SurvivalInventory::Item Type);
    /** Resolve imported equipment or return null without a warning. */
    UStaticMesh* FindEquipment(SurvivalInventory::Item Type);
    /** Bind a generated material without changing collisions or mesh transforms. */
    bool Apply(UMeshComponent& Mesh,const TCHAR* Name,int32 Index=0);
}
