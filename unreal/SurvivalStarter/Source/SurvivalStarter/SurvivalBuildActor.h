#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurvivalBuildModel.h"
#include "SurvivalBuildActor.generated.h"

class UStaticMeshComponent;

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
    /** Apply dimensions on each peer. */
    UFUNCTION()
    void OnRepPiece();
    /** Creates the blocking construction mesh. */
    ASurvivalBuildActor();
    /** Sets the recipe before FinishSpawning; only constructed pieces can be refunded. */
    void SetPiece(SurvivalBuild::Piece InPiece);
    /** Returns the paid recipe. */
    SurvivalBuild::Piece GetPiece() const {return Piece;}
    /** True only for pieces placed by the gameplay construction transaction. */
    bool IsPlayerBuilt() const {return bPlayerBuilt;}
    /** Marks a successfully paid piece. */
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
    bool bPlayerBuilt=false;
};
