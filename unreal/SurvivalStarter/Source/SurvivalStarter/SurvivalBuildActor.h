#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurvivalBuildModel.h"
#include "SurvivalBuildActor.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;

/** A persistent-in-session construction piece placed on an aligned floor. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalBuildActor : public AActor
{
    GENERATED_BODY()
public:
    /** Register authoritative world state. */
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(ReplicatedUsing=OnRepPiece)
    int32 NetPiece=-1;
    /** Hit points lost on this instance. New and legacy objects start undamaged. */
    UPROPERTY(Replicated) int32 Wear=0;
    /** Apply dimensions on each peer. */
    UFUNCTION()
    void OnRepPiece();
    /** Creates the blocking construction mesh. */
    ASurvivalBuildActor();
    /** Sets the recipe before FinishSpawning; only constructed pieces can be refunded. */
    void SetPiece(SurvivalBuild::Piece InPiece,int32 Finish=0);
    /** Add the matching roof, frame or furniture details once. */
    void DressHouse(int32 Shape);
    int32 HouseShape=0;
    int32 Surface() const {return Variant;}
    /** Returns the paid recipe. */
    SurvivalBuild::Piece GetPiece() const {return Piece;}
    /** True only for pieces placed by the gameplay construction transaction. */
    bool IsPlayerBuilt() const {return bPlayerBuilt;}
    /** Marks a successfully paid piece. */
    void ToggleDoor();
    /** A single warm light illuminates all three wicks. */
    void SetCandle(bool Lit);
    /** Persist the switch independently of the light's rendering state. */
    bool IsLit() const {return bLit;}
    void MarkPaid() {bPlayerBuilt=true;}
    /** Prevents a second refund before deferred destruction completes. */
    void MarkRefunded() {bPlayerBuilt=false;}
    /** Readable name of the selected recipe. */
    static FString PieceName(SurvivalBuild::Piece Type);
private:
    /** Build visual detail independently of the single blocking hull. */
    void RefreshStation();
    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> Details;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Mesh;
    SurvivalBuild::Piece Piece=SurvivalBuild::Piece::Floor;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Ornaments;
    UPROPERTY() TObjectPtr<UPointLightComponent> CandleLight;
    bool bLit=false;
    int32 Variant=0;
    bool bPlayerBuilt=false;
};
