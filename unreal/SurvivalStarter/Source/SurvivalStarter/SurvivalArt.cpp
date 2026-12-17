#include "SurvivalArt.h"
#include "Components/MeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UObjectGlobals.h"

/** Returns a persistent editor-imported material, or null if the optional art is absent. */
UMaterialInterface* SurvivalArt::Find(const TCHAR* Name)
{
    const FString Asset=FString::Printf(TEXT("/Game/SurvivalArt/Materials/M_%s.M_%s"),Name,Name);
    return LoadObject<UMaterialInterface>(nullptr,*Asset,nullptr,LOAD_NoWarn);
}

/** Applies a material only after successful resolution; fallback material remains untouched. */
bool SurvivalArt::Apply(UMeshComponent& Mesh,const TCHAR* Name,int32 Index)
{
    if(Index<0 || Index>=Mesh.GetNumMaterials()) return false;
    if(auto* Material=Find(Name)) {Mesh.SetMaterial(Index,Material); return true;}
    return false;
}
