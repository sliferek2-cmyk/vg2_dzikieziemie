#pragma once
#include "CoreMinimal.h"
#include "SurvivalAvatarModel.h"
#include "SurvivalInventoryModel.h"
#include "SurvivalHumanoidMotion.h"

class USkeletalMeshComponent;
class UStaticMeshComponent;
class UAnimSequence;

namespace SurvivalHumanoid {
    /** Read a verified local art-import marker and load a matching skeleton/clip set.
        Failure is deliberately non-fatal to the existing game. */
    bool Load(USkeletalMeshComponent& Visual,TMap<FName,TObjectPtr<UAnimSequence>>& Clips,
              const SurvivalAvatar::Profile& Profile,double CapsuleHalfHeight,FString& Reason);
    /** Apply existing profile geometry controls to their named morph targets. */
    void ApplyProfile(USkeletalMeshComponent& Visual,const SurvivalAvatar::Profile& Profile,double CapsuleHalfHeight);
    /** Attach a cosmetic, existing detailed tool to the imported hand bone.
        Returns false for unavailable models; no collision or game-state changes. */
    bool AttachTool(UStaticMeshComponent& Tool,USkeletalMeshComponent& Visual,SurvivalInventory::Item Item);
}
