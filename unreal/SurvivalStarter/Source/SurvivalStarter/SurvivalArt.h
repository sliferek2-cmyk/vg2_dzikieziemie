#pragma once
#include "CoreMinimal.h"

class UMeshComponent;
class UMaterialInterface;

/** Loads project-owned generated materials; missing art never prevents gameplay. */
namespace SurvivalArt
{
    /** Resolve a source material from the isolated generated-content namespace. */
    UMaterialInterface* Find(const TCHAR* Name);
    /** Bind a generated material without changing collisions or mesh transforms. */
    bool Apply(UMeshComponent& Mesh,const TCHAR* Name,int32 Index=0);
}
