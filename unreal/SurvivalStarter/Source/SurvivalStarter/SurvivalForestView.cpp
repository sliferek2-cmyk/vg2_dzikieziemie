#include "SurvivalCharacter.h"
#include "SurvivalArt.h"
#include "SurvivalHarvestActor.h"
#include "SurvivalSceneryActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

/** Swap just the tree slots when mounting or dismounting. Never modify a tree's collision or transform. */
void ASurvivalCharacter::SetForestView(bool Active)
{
    if(Active==bForestView || !GetWorld()) return;
    if(Active && ForestMasks.IsEmpty()){
        for(const TCHAR* Name : {TEXT("Leaves"),TEXT("Bark"),TEXT("PineLog"),TEXT("Needles")}){
            auto* Original=SurvivalArt::Find(Name);
            auto* Variant=SurvivalArt::Find(*(FString(TEXT("Ride"))+Name));
            auto* Mask=Variant?UMaterialInstanceDynamic::Create(Variant,this):nullptr;
            if(Original && Mask){
                ForestSurfaces.Add(Original);
                ForestMasks.Add(Mask);
            }
        }
    }
    int32 Changed=0;
    auto SwapTree=[&](UStaticMeshComponent* TreePart){
        if(!IsValid(TreePart) || !TreePart->GetStaticMesh()) return;
        for(int32 Slot=0;Slot<TreePart->GetNumMaterials();++Slot){
            auto* Current=TreePart->GetMaterial(Slot);
            for(int32 I=0;I<ForestMasks.Num();++I){
                UMaterialInterface* Base=ForestSurfaces[I].Get();
                UMaterialInterface* Mask=ForestMasks[I].Get();
                if(Current!=(Active?Base:Mask)) continue;
                TreePart->SetMaterial(Slot,Active?Mask:Base);
                ++Changed;
                break;
            }
        }
    };
    for(TActorIterator<ASurvivalHarvestActor> It(GetWorld());It;++It){
        if(It->bRock) continue;
        SwapTree(It->Crown); SwapTree(It->CrownA); SwapTree(It->CrownB);
        SwapTree(It->Trunk);
    }
    for(TActorIterator<ASurvivalSceneryActor> It(GetWorld());It;++It){
        TInlineComponentArray<UStaticMeshComponent*> Meshes(*It);
        for(auto* TreePart:Meshes){
            if(!TreePart->GetStaticMesh()) continue;
            const FName TreeName=TreePart->GetStaticMesh()->GetFName();
            if(TreeName==TEXT("SM_GladePine") || TreeName==TEXT("SM_GladePine82"))
                SwapTree(TreePart);
        }
    }
    bForestView=Active;
    if(FParse::Param(FCommandLine::Get(),TEXT("DZCheck"))){
        UE_LOG(LogTemp,Display,TEXT("ForestView active=%d slots=%d masks=%d"),Active,Changed,ForestMasks.Num());
    }
}

/** Update shared focus parameters. The shader uses the actual eye, including spring-arm shortening. */
void ASurvivalCharacter::UpdateForestView()
{
    SetForestView(RidingDemo && !bClimbing && !bBuildMode);
    if(!bForestView) return;
    const FVector P=GetActorLocation()+FVector(0,0,85);
    const FLinearColor Focus(P.X,P.Y,P.Z,1.f);
    static const FName Key(TEXT("RiderFocus"));
    for(const auto& Mask:ForestMasks) Mask->SetVectorParameterValue(Key,Focus);
}
