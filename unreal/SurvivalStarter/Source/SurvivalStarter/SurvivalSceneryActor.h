#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurvivalSceneryModel.h"
#include "SurvivalSceneryActor.generated.h"

class UInstancedStaticMeshComponent;
class USceneComponent;
class UMaterialInstanceDynamic;
class ASurvivalClimateDirector;

/** Bounded instanced test vegetation and local visible precipitation. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalSceneryActor : public AActor
{
    GENERATED_BODY()
public:
    /** Configures instanced geometry with collision disabled. */
    ASurvivalSceneryActor();
    bool Expanded=false;
    FVector ValleyOrigin=FVector::ZeroVector;
    void ExtendValley();
    void GrowBiomes();
    bool TraceTrunk(const FVector& A,const FVector& B,FVector& Contact)const;
    struct FTrunkSurface {
        FBox Bounds{ForceInit};
        TArray<FVector> Triangles;
    };
    /** Return the nearest built entrance distance in centimetres. */
    float DoorDistance(const FVector& Location) const;
    /** Animates only the visual weather mode around the local pawn. */
    virtual void Tick(float DeltaSeconds) override;
protected:
    /** Places grass once by tracing valid floors and allocates particle instances. */
    virtual void BeginPlay() override;
private:
    /** Actual locations of generated entrances, excluding failed spawns. */
    TArray<FVector> Doors;
    TArray<FTrunkSurface> Trunks;
    /** Construct a walk-in cabin with matching rendered and collision geometry. */
    void BuildCabin(const FVector& Site,double Yaw);
    /** Scatter a single non-blocking model group on traced surfaces. */
    void ScatterGlade(const TCHAR* Name,const TCHAR* Surface,int32 Count,int32 Band);
    /** Builds three blades per valid scatter candidate. */
    void PlantGrass();
    /** Textures only recognised template grid floor components during play, never the saved map. */
    void TextureDemoGround();
    /** Resolves the active calendar weather to a visual mode. */
    SurvivalScenery::Effect WeatherMode();
    /** Updates particle visibility and tint when weather changes. */
    void SetWeather(SurvivalScenery::Effect Mode);
    UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> Grass;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> Particles;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ParticleMaterial;
    UPROPERTY() TObjectPtr<ASurvivalClimateDirector> Climate;
    SurvivalScenery::Effect Current=SurvivalScenery::Effect::Clear;
    /** Refresh batched pine shader data only on first use or a mode/quality change. */
    void UpdateTreeWind(SurvivalScenery::Effect Mode);
    int32 LastWindQuality=INDEX_NONE;
    /** Sample the player and nearest other pawn at a bounded rate. */
    void UpdateGrassContacts(const FVector& Player,float DeltaSeconds);
    /** Only the two grass batches receive contact data. */
    TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> MeadowGroups;
    FVector Footprints[8]{};
    float ContactDelay=0.f;
    bool HasFootprints=false;
    double VisualTime=0.;
};
