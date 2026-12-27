#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurvivalPreviewActor.generated.h"

class UProceduralMeshComponent;
class USceneComponent;
class USceneCaptureComponent2D;
class USkeletalMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTextureRenderTarget2D;
class ASurvivalCharacter;
class USurvivalInventoryComponent;

/** Local-only character preview with its own isolated render target. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalPreviewActor : public AActor
{
    GENERATED_BODY()
public:
    /** Builds a neutral humanoid fallback and a scene capture. */
    ASurvivalPreviewActor();
    /** Synchronizes the current pawn mesh and worn clothing indicators. */
    void UpdatePreview(const ASurvivalCharacter& Character,const USurvivalInventoryComponent& Inventory);
    /** Turns the model in 45-degree increments for viewing. */
    void RotatePreview();
    void SetReviewAngle(double Degrees);
    /** Returns the live preview texture for Canvas HUD. */
    UTextureRenderTarget2D* GetTexture() const;
protected:
    /** Initializes the 320x400 local render target. */
    virtual void BeginPlay() override;
private:
    /** Adds one default geometry component to the model root. */
    UStaticMeshComponent* Part(FName Name,UStaticMesh* Mesh,const FVector& Location,const FVector& Scale);
    /** Updates visibility of the fallback garment meshes from actual worn state. */
    void SetClothes(const USurvivalInventoryComponent& Inventory,bool bProxy);
    /** Displays a stylized weapon silhouette in either identical preview holder. */
    void SetWeaponPreview(const USurvivalInventoryComponent& Inventory,int32 Slot,int32 Main,int32 DetailA,int32 DetailB,bool bProxy);
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Avatar;
    UPROPERTY() TObjectPtr<USceneComponent> Root;
    UPROPERTY() TObjectPtr<USceneComponent> ModelRoot;
    UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Capture;
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> Skeletal;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Target;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Body;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Clothing;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ImportedEquipment;
};
