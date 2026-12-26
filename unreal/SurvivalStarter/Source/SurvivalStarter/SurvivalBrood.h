#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SurvivalCombatModel.h"
#include "SurvivalBestiary.h"
#include "SurvivalRagdoll.h"
#include "SurvivalNight.h"
#include "SurvivalLocomotion.h"
#include "SurvivalGuardRead.h"
#include "SurvivalFinisher.h"
#include "SurvivalSentinel.h"
#include "SurvivalSentinelRag.h"
#include "SurvivalOrcActing.h"
#include "SurvivalOrcArmour.h"
#include "SurvivalWounds.h"
#include "SurvivalArrowRecovery.h"
#include "SurvivalBrood.generated.h"

class UMeshComponent;

/** A single collision capsule drives a licensed animated opponent. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalBrood : public ACharacter
{
    GENERATED_BODY()
public:
    /** Construct only a capsule and a skinned render surface. */
    ASurvivalBrood();
    struct FShotSurface {
        FIntVector Triangle=FIntVector(-1,-1,-1);
        FVector Weights=FVector::ZeroVector;
        FVector Direction=FVector::ForwardVector;
        DzWound::Zone Zone=DzWound::Zone::Body;
    };
    DzWound::State Wounds;
    FShotSurface LocateArrow(FVector Contact,FVector Flight) const;
    void EmbedArrow(const FShotSurface& Shot,SurvivalInventory::Item Bow);
    DzRecovery::Result RecoverArrows(class USurvivalInventoryComponent& Pack);
    int32 ArrowCount()const{return Embedded.Num();}
    /** Load and verify the selected bind mesh before beginning the encounter. */
    bool Configure(int32 EntryId,int32 Variant=INDEX_NONE);
    int32 PatrolModel=INDEX_NONE;
    float PatrolStep=0,PatrolMotion=0;
    FBox PatrolBounds() const;
    /** Match animation phase to combat time, including interrupted attacks. */
    void PoseLegs(float Dt,float WildlifeSpeed=-1.f);
    /** Finish a defeated creature without blocking the next fight. */
    void Defeat(const FVector& Impulse,float Damage);
    /** Drive death animation after the hero drops its target reference. */
    virtual void Tick(float DeltaSeconds) override;
    /** Localized labels shared by selection and the live HUD. */
    static const TCHAR* Title(int32 EntryId);
    /** Readable warning for the current attack. */
    const TCHAR* Warning() const;
    /** Respond to a surviving hit in local space. */
    void ReactToImpact(const FVector& Impulse);
    /** Try a leap, avoidance step or low obstacle traversal before regular chase. */
    bool TryCreatureMove(const FVector& Gap,bool Clear);
    /** Step around repeated shield blocks when there is walkable ground. */
    bool ReadGuard(float Dt,float Range,bool Clear,bool Guarding,float Facing);
    /** Enter a temporary ragdoll without triggering loot or death. */
    bool KnockDown(bool Heavy,float Distance,const FVector& Impulse);
    /** Use the displaced pelvis for close-range finishing attacks. */
    FVector StrikePoint()const;
    /** Current physical pelvis, also during the first and last phases of the fall. */
    FVector PhysicalHip()const;
    DzFinish::Down Prone;
    /** Negative while the ordinary fall solver owns the pose. */
    float RollPhase=-1,RollTravel=0;
    DzPlayerFall::Route RollRoute=DzPlayerFall::Route::Back;
    /** Lock a clear corridor in the original facing frame. */
    bool SelectRoll(const ACharacter& Mover,bool PreferRight);
    /** Resolve the locked route for swept movement. */
    FVector RollAxis() const;
    /** Check support and blocking geometry for both combatants. */
    static bool RollCorridor(const ACharacter& Actor,const FVector& Back,const AActor* Ignore);
    DzPlayerFall::Ground GroundGuard;
    /** Replay actors advance exactly one 50 Hz simulation tick per rendered frame. */
    bool MovieStep=false;
    DzGuard::Read GuardRead;
    DzNight::Enemy Brain;
    DzSentinel::Fighter Sentinel;
    DzIron::Bust IronModel;
    DzKit::Loadout Armour;
    DzKit::Sections Garments;
    SurvivalInventory::Item DrawnGear=SurvivalInventory::Item::None;
    /** Animate one independently removable chest or shoulder section. */
    void RenderPlate(int32 Piece,const DzSentinel::Frames* Physical);
    DzIron::Acting Performance;
    UPROPERTY(Transient) TObjectPtr<class UAudioComponent> OrcSpeaker;
    uint32 VoiceSequence=0;
    double VoiceStop=-1;
    /** Submit each new phrase to UE and, during the demo, to the frame-locked recorder. */
    void SpeakOrc();
    UPROPERTY(Transient) TObjectPtr<class UAudioComponent> PlateSpeaker;
    double PlateStop=-1;
    /** Play an equipment impact separately from the face. */
    void StrikeSound(int32 MaterialIndex,bool Broken);
    std::vector<DzIron::Morph> FaceShapes;
    double FaceTime=-1;
    /** Upload the licensed body with live tangent frames. */
    void RenderIron(bool Initial,const DzSentinel::Frames* Physical);
    /** Spawn a human opponent without requiring a donor skeleton. */
    bool ConfigureSentinel(int32 Rank);
    /** Resolve the name displayed above the opponent's health bar. */
    const TCHAR* EncounterName()const;
    double Pulse=0;
private:
    struct FArrowPin {
        TWeakObjectPtr<UMeshComponent> Shaft;
        FIntVector Vertices;
        FVector Weights,Normal,Direction;
        double Tail=0;
    };
    TArray<FArrowPin> Embedded;
    DzRecovery::Batch Recovery;
    void UpdatePins();
    void ClearPins();
    /** Move the collider and rebase physical particles without an impulse. */
    void TickGuardRoll(float Dt);
    /** Reuse one vertex buffer and fixed topology for all clips. */
    void RenderPose(int32 Clip,float Phase,bool Initial=false);
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> BodySurface;
    DzBestiary::Mesh Model;
    /** Update the articulated militia model using the current guard and attack state. */
    void RenderSentinel(bool Initial=false);
    /** Capture the current stance so death works during walking and attack. */
    DzBestiary::Matrix LastLivePose[128]{};
    /** Sweep a joint sphere against the live level in world coordinates. */
    void SweepJoint(DzRag::Particle& Joint,float InverseMass);
    /** Test-only terrain for deterministic packaged combat replays. */
    void Fixture(const FVector& Origin,const FVector& Direction);
    /** Procedural sequence exclusively for the paired sickle appendages. */
    DzSickle::Drive SickleDrive;
    DzSickle::Stride Gait;
    float DodgeTime=0,DodgeSide=1,LeapCooldown=0;
    /** Return surface height in the unscaled skin frame. */
    float FloorAt(DzRag::V Point) const;
    DzSentinel::Pose SentinelPose{};
    DzRag::Body Doll;
    float Remainder=0;
    int32 WorldContacts=0,FixtureContacts=0;
    /** Check actual travel of the opt-in Chaos test prop independently of contact count. */
    TWeakObjectPtr<class UStaticMeshComponent> TestBox;
    FVector BoxStart=FVector::ZeroVector;
    int32 BoxHits=0;
    bool Reported=false;
    /** Local horizontal impulse latched on the lethal frame. */
    float FallX=-1,FallY=0,FallDamage=0;
    TArray<FVector> Positions,Normals;
    TArray<FVector2D> Channels;
    TArray<FColor> Colors;
    float FollowThrough=0,Elapsed=0,DeathTime=0;
    bool WasWarning=false,Dying=false;
};
