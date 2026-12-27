#pragma once
#include "SurvivalExpedition.h"

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SurvivalHarvestModel.h"
#include "SurvivalBuildModel.h"
#include "SurvivalIntent.h"
#include "SurvivalMovementModel.h"
#include "SurvivalMotion.h"
#include "SurvivalAvatarModel.h"
#include "SurvivalVitalsComponent.h"
#include "SurvivalLadderModel.h"
#include "SurvivalCombatModel.h"
#include "SurvivalBladeGuard.h"
#include "SurvivalShieldGuard.h"
#include "SurvivalEvasion.h"
#include "SurvivalFootwork.h"
#include "SurvivalPlayerFall.h"
#include "SurvivalPackDuel.h"
#include "SurvivalOrcVoice.h"
#include "SurvivalMapSelection.h"
#include "MiraState.h"
#include "SurvivalArrowRecovery.h"
#include "SurvivalCharacter.generated.h"

class USceneComponent;
class UCameraComponent;
class USpringArmComponent;
class USurvivalVitalsComponent;
class USurvivalInventoryComponent;
class ASurvivalPreviewActor;
class ASurvivalMentorActor;
class ASurvivalMineLadder;
class UTextureRenderTarget2D;
class UStaticMesh;
class UStaticMeshComponent;
class USkeletalMeshComponent;

/** Third-person player with movement, stamina-aware sprinting and ray-based item interaction. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalCharacter : public ACharacter
{
    GENERATED_BODY()
    bool RidingDemo=false, WalkDemo=false,SideView=false;
    int32 PunchSide=-1;
    bool ChainSettled=false,FigureChainSettled=false;
    UPROPERTY(Transient) TObjectPtr<class UProceduralMeshComponent> FigureArmour;
    UPROPERTY(Transient) TObjectPtr<class UProceduralMeshComponent> Figure;
    UPROPERTY(Transient) TObjectPtr<class UProceduralMeshComponent> FigureWeapon;
    UPROPERTY(Transient) TObjectPtr<class UProceduralMeshComponent> FigureArrow;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> FigureTool;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> FigureShield;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> FigureShaft;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> FigureUpper;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> FigureLower;
    TArray<FVector> FigureRest,FigureNormals,FigurePos,FigureN;
    TArray<FColor> FigureColors;
    SurvivalAvatar::Profile FigureStyle;
    FQuat FigureAlignment=FQuat::Identity;
    int32 FigureItem=-1,FigurePlate=-1;
    void HideFigure();
    bool PoseFigure(float Dt);
    bool OutsideView()const;
    DzMotion::Motion FigureMotion;
    int32 MotionFrame=0;
    int32 HarnessShown[6]={};
    double HarnessWind=0;
    void CheckMotion();
    double DemoPhase=0, DemoSnow=0, DemoWet=0;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> DemoParts;
    UPROPERTY(Transient) TObjectPtr<class UProceduralMeshComponent> RiderMesh;
    double RiderCycle=0;
    int32 RideTestFrame=0;
    bool bForestView=false;
    UPROPERTY(Transient) TArray<TObjectPtr<class UMaterialInterface>> ForestSurfaces;
    UPROPERTY(Transient) TArray<TObjectPtr<class UMaterialInstanceDynamic>> ForestMasks;
    /** Change tree materials only at the two ends of a ride. */
    void SetForestView(bool Active);
    /** Keep a clear sight line from the local camera to the saddle. */
    void UpdateForestView();
    bool DemoGrant=false;
    bool AnimateRider(float Dt,double Speed);
    void RideCheck();
    void MentorCheck();
    void GuideCheck();
    void CameraCheck();
    void ValleyCheck();
    TWeakObjectPtr<class ASurvivalSceneryActor> Valley;
    int32 Strip=1;
    DzLoot::Bag LocalGoods;
    DzExpedition::Chart Exploration;
    int32 LastChartPixel=-1,RecipeRank=0,RecipeChoice=0;
    bool Workshop=false;
    int32 ArmourTab=0,ArmourRow=0;
    FString WorkshopNote;
    void MakeRegional();
    void WorkshopInput();
    float GoodsClock=0.f;
    bool Atlas=false;
    int Survey=0;
    DzFieldUI::MapSelection MapChoice;
    /** Read map controls only in the open solo valley map. */
    void NavigateMap();
    bool PlanStrip(TArray<FVector>& Centers,FVector& Extent,FQuat& Rotation) const;
    void PlaceStrip();
    void GatherLocal();
    FVector GuideOrigin=FVector::ZeroVector;
    void DemoTick(float Dt);


    /** Test-only access to the actual creator acceptance action. */
    friend class FDZWorldVisualCommand;

public:
    /** Creates camera, spring arm, and vital component. */
    ASurvivalCharacter();
    /** Record the direct voice feed at its onset on the fixed-rate capture timeline. */
    void RecordOrcVoice(int32 Rank,DzVoice::Call Cue,const std::vector<int16_t>& PCM);

    /** Configures key bindings. */
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    /** Keeps actual movement speed consistent with the energy state. */
    virtual void Tick(float DeltaSeconds) override;

    /** True when the expanded session journal is shown. */
    bool IsJournalOpen() const {return bJournalOpen;}
    /** Locates the mentor in this world for a HUD direction hint. */
    bool GetMentorLocation(FVector& Location) const;
    /** Current inventory character preview texture. */
    UTextureRenderTarget2D* GetPreviewTexture() const;
    /** Current survival resources (accessible to native HUD and Blueprints). */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Survival")
    TObjectPtr<USurvivalVitalsComponent> Vitals;

    /** Player backpack. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Inventory")
    TObjectPtr<USurvivalInventoryComponent> Inventory;

    /** Whether the inventory overlay is visible. */
    bool IsInventoryOpen() const { return bInventoryOpen; }
    /** Index of selected slot. */
    int32 GetSelectedSlot() const { return SelectedSlot; }
    /** Index of marked source, or -1. */
    int32 GetMarkedSlot() const { return MarkedSlot; }
    /** True when click input is used to place constructions. */
    bool IsBuildMode() const {return bBuildMode;}
    /** Current recipe and control hints for the HUD. */
    FString GetBuildHint() const;
    /** Currently highlighted recipe. */
    SurvivalBuild::Piece SelectedProject() const { return BuildPiece; }
    /** Current starter tool name shown on the HUD. */
    FString GetToolName() const;
    /** Return the equipped slot selected for use, or -1 for hands. */
    int32 ActiveGearSlot() const;
    /** Context prompt for a reachable harvest node, empty otherwise. */
    FString GetHarvestPrompt() const;
    /** Select a valid slot from HUD or keyboard. */
    void SelectSlot(int32 Index);

protected:
    /** Grants a small starter kit once for this spawned pawn. */
    virtual void BeginPlay() override;
    /** Releases the temporary preview when the pawn leaves play. */
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
    /** Working profile for the HUD and its isolated scene capture. */
    const SurvivalAvatar::Profile& AvatarStyle() const {return Appearance;}
    /** True until the initial appearance is accepted. */
    bool IsCreatingPlayer() const {return bStartingStyle;}
    /** Selected slider, or -1 outside the editor. */
    int32 AvatarRow() const {return StyleRow;}
    /** Camera zoom is deliberately excluded from the saved profile. */
    bool CanUndoStyle() const {return StyleHistory.pos>0;}
    bool CanRedoStyle() const {return StyleHistory.pos<StyleHistory.last;}
    bool FaceView() const {return bPortrait;}
    /** Settlement overlay text is derived from the authoritative clock actor. */
    FString TownText() const;
    /** Observe shared world facts once per settlement tick on the server. */
    void ObserveSettlement(const DzWorld::Town& Town,const DzWorld::Sites& Sites);
private:
    /** Owner-only replication keeps inventory private. */
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(ReplicatedUsing=OnRepPack)
    TArray<int32> NetPack;
    UPROPERTY(ReplicatedUsing=OnRepBars)
    FSurvivalVitals NetBars;
    /** Decode an authoritative pack after it changes. */
    UFUNCTION()
    void OnRepPack();
    /** Refresh normalized survival values. */
    UFUNCTION()
    void OnRepBars();
    /** Submit input when a remote player owns this pawn. */
    bool ForwardIntent(DzWorld::Intent Op,int32 A=0,int32 B=0);
    /** Recheck action parameters and spend resources only on the server. */
    UFUNCTION(Server,Reliable)
    void ServerIntent(int32 Code,int32 A,int32 B);
    /** Sample replicated data at a bounded cadence. */
    void SyncOwner(float Seconds);
    /** Bind one installation identifier to this owning connection. */
    UFUNCTION(Server,Reliable)
    void ServerBindHero(FGuid Key);
    /** Request a single point purchase without supplying XP or derived values. */
    UFUNCTION(Server,Reliable)
    void ServerTrainHero(int32 Row,bool Attribute,int32 Expected);
    /** Bind, restore and synchronize separate LAN profiles. */
    void TickLanHero();
    /** Commit changes on authority before the pawn disappears. */
    void FlushLanHero();
    /** Authoritative profile snapshot for disk and replication. */
    bool EncodeLanHero(TArray<int32>& Out) const;
    /** Isolated multiplayer acceptance test, enabled only by command line. */
    void CheckLanHero();
    FGuid LanHeroKey;
    TArray<int32> LastHeroSave;
    int32 HeroGeneration=0;
    bool LanBound=false,LanRequested=false,LanChecked=false,LanSent=false;
    double LanCaptureTime=0.;
    double SyncDelay=0.,NextIntent=0.;
    /** Ladder interaction is deliberately solo-only and never saved mid-air. */
    TWeakObjectPtr<ASurvivalMineLadder> MineLadder;
    DzLadder::State LadderState;
    bool bClimbing=false;
    float LadderAxis=0;
    /** Find a valid grounded approach in the authored shaft. */
    ASurvivalMineLadder* NearbyLadder() const;
    /** Handle mounting/dismounting before normal E interactions. */
    bool InteractLadder();
    /** Advance a swept ladder step or release invalid anchors. */
    void TickLadder(float Seconds);
    /** Optional imported skinned climb visual, only shown while on a ladder. */
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> ClimbVisual;
    bool bClimbVisualActive=false;
    bool bClimbPriorMeshVisible=false;
    /** Load the matching body/clip pair, and leave the normal player unchanged on failure. */
    void StartClimbVisual();
    /** Sample the clip by confirmed vertical position; pause/reverse without drift. */
    void UpdateClimbVisual();
    /** Restore the character's original mesh visibility. */
    void StopClimbVisual();
    /** Block checkpoints while attached to the ladder. */
    void SaveOutsideLadder();
    /** Write a rotating solo checkpoint. */
    void SaveWorld();
    /** Restore only from the startup screen. */
    void LoadWorld();
    /** Disable persistent loading in the intentionally session-only exploration test map. */
    void LoadOutsideMine();
    /** Import an optional legacy solo JSON without replacing any checkpoints. */
    void ImportLegacy();
    /** Disable importing persistent legacy saves in the exploration test map. */
    void ImportOutsideMine();
    /** Stage validated data before committing it to the active world. */
    void ApplyCheckpoint(const DzWorld::Snapshot& State);
    /** Open or close the settlement command panel. */
    void ToggleTown();
    /** Select a command. */
    void NextTown();
    /** Select inventory type or seed. */
    void NextGoods();
    /** Request one action from the authority. */
    void UseTown();
    /** Validate and apply one settlement command on the server. */
    UFUNCTION(Server,Reliable)
    void ServerTown(int32 CommandId,int32 GoodsId);
    bool bTownPanel=false;
    int32 TownAction=0;
    int32 TownGoods=1;
    double NextTownUse=0.;

    SurvivalAvatar::Profile Appearance,PreviousStyle;
    /** Open once when the local player controller is ready. */
    void StartCreator();
    /** Commit the initial profile and release our pause. */
    void EnterWorld();
    bool bStyleStarted=false;
    /** The character sheet never pauses the world. */
    bool SheetVisible() const;
    /** Open or dismiss the character sheet. */
    void ToggleHeroSheet();
    /** Cycle backwards through disciplines. */
    void PreviousDiscipline();
    /** Cycle forwards through disciplines. */
    void NextDiscipline();
    /** Commit a single eligible talent point. */
    void TrainHero();
    /** Exercise the packaged hero sheet and a separate QA save slot. */
    void CheckHeroProgress();
    /** Offline packaged market and map input regression. */
    void CheckMarketUI(int32 Frame);
    bool MarketCaptured=false;
    int32 HeroTestTick=0;
    /** Toggle between practice and the four permanent attribute branches. */
    void ToggleAttributes();
    int32 AttributesOpen=0;
    float TravelCm=0.f;
    /** Map the viewport or a QA mouse sample into the tree's coordinate space. */
    void ReadTreePointer(bool Click);
    /** Update preview only after actual pointer movement, preserving keyboard focus. */
    void TreePointer(float X,float Y,bool Click);
    /** Share an identical cursor lifecycle for solo and connected players. */
    void SetTreeCursor(bool Open);
    /** Inject a design-space sample into the normal game pointer reader for packaged tests. */
    void SampleTreeMouse(float X,float Y);
    float TreeX=-1.f,TreeY=-1.f;
    int32 TreeHover=-1;
    bool TreeMouseQA=true;
    bool HeroSheetOpen=false;
    /** Cycle through practice, trained and locked nodes without spending a point. */
    void InspectHeroNode();
    int32 HeroPreview=-1;
    int32 HeroSelection=0;
    bool bStartingStyle=false;
    bool bStylePaused=false;
    SurvivalAvatar::History StyleHistory;
    int32 CreatorFrame=0;
    int32 StyleRow=-1;
    void ChooseStyle(int32 Field,int32 Choice);
    void ReviewCreator();
    bool bPortrait=false;
    /** Open the editor or commit a local profile. */
    void ToggleStyle();
    /** Turn on portrait framing without altering gameplay FOV. */
    void TogglePortrait();
    /** Move between fields or adjust the selected value. */
    void EditStyle(int32 RowDelta,int32 ValueDelta);
    /** Persist only validated numeric preferences. */
    void StyleConfig(bool Save);
    /** Opens the passive journal panel, mutually exclusive with the backpack. */
    void ToggleJournal();
    /** Enables free testing and freezes the narrative until restarting Play. */
    void EnableSandbox();
    /** Request a sandbox loadout and refresh the equipment preview. */
    void OpenArmory();
    /** Spawns one mentor if the level has none, using valid nearby ground. */
    void SpawnMentor();
    /** Returns the mentor if physically nearby with unobstructed line of sight. */
    ASurvivalMentorActor* FindNearbyMentor() const;
    bool bJournalOpen=false;
    /** Starts capsule-aware crouching while Ctrl is held. */
    void StartCrouch();
    /** Releases crouching; native character code handles low ceiling clearance. */
    void StopCrouch();
    /** Creates/refreshes the isolated model capture while the backpack is open. */
    void RefreshPreview();
    /** Destroys the inventory-only model capture. */
    void ClosePreview();
    /** Rotates the displayed model. */
    void RotatePreview();
    bool bCrouchHeld=false;
    UPROPERTY() TObjectPtr<ASurvivalPreviewActor> Preview;
    /** Opens and closes the backpack without pausing survival simulation. */
    void ToggleInventory();
    /** Selects the previous grid cell. */
    void SelectLeft();
    /** Selects the next grid cell. */
    void SelectRight();
    /** Selects the previous grid row. */
    void SelectUp();
    /** Selects the next grid row. */
    void SelectDown();
    /** Selects quick slot 1. */
    void SelectOne();
    /** Selects quick slot 2. */
    void SelectTwo();
    /** Selects quick slot 3. */
    void SelectThree();
    /** Selects quick slot 4. */
    void SelectFour();
    /** Uses one item from the selected slot. */
    void UseSelected();
    /** Drops one item. */
    void DropOne();
    /** Drops the entire selected stack. */
    void DropStack();
    /** Spawns the pickup before removing the exact quantity. */
    void DropSelected(bool bWholeStack);
    /** Splits the selected stack. */
    void SplitSelected();
    /** Marks a source or moves it to the currently selected slot. */
    void MarkOrMove();
    /** Selects the slot under the mouse pointer. */
    void InventoryClick();
    /** Refresh viewport input capture when changing overlays. */
    void FieldInput();
    /** Dispatch one click to a modal panel or belt, consuming even background clicks. */
    bool FieldPress();
    /** Transfer only when a live source stack is released on a compatible target. */
    void FieldRelease();
    /** Select a shortcut through normal equipment controls. */
    void BeltSelect(int32 Key);
    /** Test a complete pointer gesture through the engine input queue. */
    void FieldQA(int32 Frame);
    bool BeltPointer=false,FieldCaptured=false;
    int32 DragFrom=-1,DragType=0,DragCount=0;
    /** A held click is locked to the resource under the initial press. */
    TWeakObjectPtr<AActor> HeldNode;
    /** Repeat only after recovery while aim and equipment remain valid. */
    void ContinueGathering();
    /** Right-click an occupied equipment slot to return its item to the backpack. */
    void InventoryUnequipClick();
    /** Rotates camera horizontally only outside inventory. */
    void LookYaw(float Value);
    /** Rotates camera vertically only outside inventory. */
    void LookPitch(float Value);
    /** Jumps only when the inventory is closed. */
    void TryJump();
    bool bInventoryOpen=false;
    int32 SelectedSlot=0;
    int32 MarkedSlot=-1;

    /** Moves on the camera's forward plane. */
    void MoveForward(float Value);

    /** Moves on the camera's right plane. */
    void MoveRight(float Value);

    /** Zoom the active view, or route wheel input to the building tools. */
    void ZoomCamera(float Value);

    /** Anchor the ordinary view at the eyes or position the external camera. */
    void UpdateCameraZoom(float DeltaSeconds);

    /** Keep optical zoom independent of chase-camera distance. */
    float TargetEyeFov=90.f;
    bool EyeView() const;
    /** Desired external arm length. */
    float TargetCameraDistance = 340.f;

    /** Maximum collection distance from the character, independent of zoom. */
    static constexpr float InteractionReach = 150.f;

    /** Activates requested sprint input. */
    void StartSprint();

    /** Deactivates requested sprint input. */
    void StopSprint();

    /** Toggle construction, cycle recipe or rotate the piece by 90 degrees. */
    void ToggleBuild();
    /** Cycle the selected build recipe. */
    void NextBuild();
    /** Rotate a build piece one quarter turn. */
    void RotateBuild();
    /** Locate a valid grid cell and reject occupied/unsupported sites. */
    bool FindBuildSite(FVector& Center,FVector& Extent,FQuat& Rotation,const FVector* Requested=nullptr) const;
    /** Draw a one-frame valid/invalid build outline. */
    void DrawBuildPreview() const;
    /** Spawn and pay for a valid construction, atomically in the solo game. */
    void PlaceBuild();
    /** Refund and remove a player-built targeted piece; no duplicate refunds. */
    void DemolishBuild();
    friend class ASurvivalHUD;
    int TrackBiome=-1, TrackNode=-1;
    void MiraHunt(int Region,int EnemyLevel);
    // Drop transient contract actors when replacing the saved campaign.
    void ClearGreatHunts();
    void MiraContract(bool Accept);
    void MiraTrace(bool Accept);
    int HuntTab=0,OathChoice=0,GuardTab=0,GuardPick=0;
    void MiraOath(bool Accept);
    void MiraOathSecond();
    void MiraDebtSecond();
    void MiraDebt(bool Accept);
    void MiraAsh(bool Accept);
    void MiraVerdict(bool Accept);
    void MiraAfter(bool Accept);
    void MiraLegacyEnd(bool Accept);
    void MiraMigration(float Dt);
    int ConvoyAlert[10]{};
    void MiraGuard(bool Accept);
    // Shared hit, death and encounter cleanup for guards and garden traps.
    bool MiraSettlementHit(int K,int Id,FVector From,int Index,int TrapDamage=0);
    // Override pursuit only for the current garden raider.
    bool MiraTrapMove(class ASurvivalBrood* Enemy,float Dt);
    void MiraNightKill(int Slot);
    void MiraPatrol(int K,int Delta);
    void MiraGuardKill(int Region,const FVector& Death);
    void ClearMiraHamlets();
    TWeakObjectPtr<class AMiraHamlet> Hamlets[10];
    double MigrationFraction=0.;
    FVector MiraDestination() const;
    FMiraState Mira;
    bool MiraOpen=false, MiraBuilt=false;
    int PageM=0, PickM=0, PuzzleM=0, RaceM=0, KiteM=20, GoalM=1, FrameM=0;
    double ClockM=0, RaceTimeM=0, NoteTimeM=0;
    FString NoteM,TitleM,HintM,ActionM,ChoiceM;
    void MiraTick(float Dt);
    void MiraAction(bool Accept);
    void MiraQA();
    void MiraBuild();
    void MiraCave(int R,int G);
    void MiraStation(int R,int G);
    void MiraUpdatePile(int N);
    bool MiraNear(int G) const;
    bool MiraInteract();
    int MiraRaw(int K) const;
    bool MiraGather(int K);
    bool MiraCraft(int K,int Count);
    bool MiraPrepare(int K,int Qty,int Target,bool Accept);
    void MiraSay(const FString& Text);
    void MiraTestCaves();
    TWeakObjectPtr<UStaticMeshComponent> MiraPiles[56][4];
    int RecipeM=-1, BatchM=0;
    FString SupplyM, PromptM;
    void MiraReward(int Points,int Factor,const FString& Outcome);
    FVector MiraPoint(int RealmId,int Index) const;

    bool MenuVisible=false,MenuPaused=false,ConfirmExit=false,FreeBuildCursor=false;
    int32 MenuSelection=0;
    FVector2D TestPointer=FVector2D(-1,-1);
    void EscapeMenu();
    void MenuAction(int32 Button);
    bool BuildPointer() const {return bBuildMode && FreeBuildCursor;}
    int32 PanelHit(bool Menu) const;
    bool PointerXY(float& X,float& Y) const;
    bool BuildRay(FVector& Origin,FVector& Dir) const;
    void BuilderInput();
    void BuildClick();
    bool Removing=false;
    int32 PageIndex=0,FocusRecipe=0,BuildFinish=0;
    bool PlanKeyboard=false;
    FVector2D PlanPointer=FVector2D(-1,-1);
    void OpenPlans(bool Show);
    void ChoosePlan(int32 Id);
    void ShiftPlan(int32 Step);
    void ShiftPage(int32 Step);
    class ASurvivalBuildActor* AimedPiece() const;
    int32 Affordable(int32 Id) const;
    void CheckBuilding();
    /** Automated two-launch durability and checkpoint scenario. */
    void CheckWear();
    FVector HouseOrigin=FVector::ZeroVector;
    /** Place the optional furnished home on the valley clearing. */
    void CreateHouse();
    /** Offscreen input and geometry verification. */
    void HouseCheck();
    /** Scripted lumber test using the live harvesting model. */
    void TreeCheck();
    /** Prevent both tool damage and demolition from orphaning another part. */
    bool CarriesLoad(const ASurvivalBuildActor* Built) const;
    /** Repair the targeted piece using its original material. */
    void RepairTarget();
    /** Confirm close tool reach and line of sight. */
    ASurvivalBuildActor* SwingPiece(FHitResult* Hit=nullptr) const;
    bool bBuildMode=false;
    SurvivalBuild::Piece BuildPiece=SurvivalBuild::Piece::Floor;
    int32 BuildQuarter=0;
    /** Locate the first visible actor in interaction range. */
    AActor* FindInteractionTarget(FHitResult* OutHit=nullptr) const;
    /** Select starter axe, pickaxe or empty hands. */
    void EquipAxe();
    void EquipPickaxe();
    void EquipHands();
    /** Selects a weapon if the weapon slot is occupied. */
    void EquipWeapon();
    /** Selects the second weapon slot. */
    void EquipBackupWeapon();
    /** Resolves either active weapon slot and validates its current contents. */
    void SelectWeaponSlot(int32 Slot);
    /** Refreshes selected static equipment only on an actual item or view-state change. */
    void UpdateHeldVisual();
    UPROPERTY() TObjectPtr<UStaticMeshComponent> HeldVisual;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> HeldFallback;
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> ForgeHeld;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> GripHand;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> GripSleeve;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> LeftFist;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> LeftSleeve;
    /** Aim the cuff away from the wrist toward a camera-local elbow. */
    void TrackWrist();
    /** Shield stays camera-relative while the right hand moves independently. */
    UPROPERTY() TObjectPtr<UStaticMeshComponent> OffhandShield;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> RegionalShield;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> FigureBuckler;
    int32 FigureShieldId=-1;
    bool bShieldShown=false;
    int32 LastVisualItem=-1;
    bool bLastVisualVisible=false;
    /** Resolves held harvesting tool against the actual equipped inventory. */
    SurvivalHarvest::Tool ActiveHarvestTool() const;
    /** Whether the equipped weapon slot is selected. */
    int32 ActiveWeaponSlot=-1;
    /** Standalone Dolina ecology. The arena uses isolated tests and no ambient packs. */
    TSharedPtr<DzEco::World> Wildlife;
    TArray<TWeakObjectPtr<class ASurvivalBrood>> WildActors;
    TWeakObjectPtr<class ASurvivalClimateDirector> WildClock;
    UPROPERTY(Transient) TObjectPtr<class UInstancedStaticMeshComponent> DenStones;
    DzPack::Group WildGroup;
    /** Focus the correct body for projectiles and the HP bar. */
    bool FocusWild(AActor* Target);
    /** Snapshot range, visibility, aim and pending attacks for the controller. */
    DzPack::View PackView() const;
    /** Release a single wildlife slot without clearing surviving attackers. */
    void ReleaseMember(int32 Index,bool Killed);
    /** Start an isolated challenge with three militia fighters. */
    void StartSentinels();
    /** Attempt a single spawn on visible, walkable ground. */
    ASurvivalBrood* SpawnSentinel(int32 Rank);
    /** Inform defenders of the visible start of a paid sword swing. */
    void WarnSentinels();
    /** Prune vanished enemies, then choose a surviving target under the reticle. */
    void RefreshPack();
    /** Advance every participant once per frame with one shared attack opportunity. */
    void TickPack(float Dt);
    int32 WildDuel=INDEX_NONE;
    float WildAccumulator=0;
    /** Fixed time population updates, with nearby visuals interpolated each frame. */
    void TickWildlife(float Dt);
    /** Instantiate the visible nest markers once per valley. */
    void CreateDens();
    /** Project population coordinates to the actual valley triangulation. */
    FVector WildSite(DzEco::Point Point) const;
    /** Materialize a nearby animal with its current health and existing animation. */
    ASurvivalBrood* CreateWildActor(int32 Index);
    /** Reserve a nearby den for the player encounter. */
    void EngageWild(int32 Index);
    /** Return a disengaged animal or register a player kill and its cooldown. */
    void LeaveWild(bool Killed);
    /** Dispose of streaming actors on map exit. */
    void ClearWildlife();
    /** Open a single solo encounter on valid ground. */
    void StartDuel();
    /** Cycle the encounter before spawning, never during a fight. */
    void NextMonster();
    int32 SelectedMonster=0;
    /** Supply the disposable arena and position the player on the valley road. */
    void PrepareArena();
    /** Replay real keyboard and mouse events only under the explicit QA flags. */
    void DuelCheck();
    bool Training=false;
    int32 DuelFrame=0,KillFrame=0,FinalDrawFrame=0;
    /** Cinematic focus used solely by the packaged test. */
    FVector FallFocus=FVector::ZeroVector;
    bool ShotConfirmed=false,BlockConfirmed=false;
    /** Route clicks exclusively to combat when an encounter and weapon are active. */
    bool TryCombat();
    /** Resolve the active inventory slot, excluding UI and traversal modes. */
    SurvivalInventory::Item CombatWeapon() const;
    /** Select a stack of improvised ammunition. */
    int32 AmmoSlot(SurvivalInventory::Item Weapon) const;
    /** Advance defense, attacks and the monster once per game frame. */
    void TickDuel(float Dt);
    /** Sweep a ballistic projectile against cover and the monster. */
    void TickMissile(float Dt);
    /** Face, pursue, warn and resolve one bite. */
    void TickMonster(float Dt,ASurvivalBrood* Enemy,bool Allowed=true,float Wing=0);
    /** Own the single lethal transition and reward. */
    void HitMonster(float Damage,const FVector& Impulse,bool Projectile=false);
    /** Animate the weapon and shield in camera space. */
    void PoseCombat(float Dt);
    /** Launch a missile after the inventory confirms the cost. */
    void FireMissile(int32 Slot);
    /** Test line of sight from the hero to the monster. */
    bool MonsterVisible(ASurvivalBrood* Other=nullptr) const;
    /** Provide the HUD with health, warning and action text. */
    FString DuelLabel() const;
    /** Floating combat results survive the enemy's destruction. */
    DzCombat::Feedback DuelFeedback;
    TWeakObjectPtr<class ASurvivalBrood> DuelTarget;
    DzCombat::Action Attack;
    DzSword::Sweep SwordSweep;
    DzSword::Chain SwordChain;
    DzFinish::Cut SwordCut=DzFinish::Cut::Auto;
    bool HeavyShield=false;
    /** Resolve a single downward or rising contact at the impact frame. */
    void StrikeVertical(ASurvivalBrood* Enemy,const DzSword::Target& Target);
    DzSword::Bash ShieldBash;
    TWeakObjectPtr<class ASurvivalBrood> PushedEnemy;
    FVector PushDirection=FVector::ZeroVector;
    FVector ShieldRest=FVector::ZeroVector;
    FQuat ShieldAlignment=FQuat::Identity;
    /** Interrupt the selected attacker and start swept displacement. */
    void PushWithShield(ASurvivalBrood* Enemy);
    /** Resolve shield contact and move the victim up to blocking geometry. */
    void TickShieldBash(float Dt);
    DzPlayerFall::State PlayerFall;
    /** Standalone capture only. Two consecutive takes use the same arena. */
    void GroundMovie();
    /** Standalone player-side agent, never enabled in regular play. */
    void ValleyBattle(float Dt);
    void BiomeTour(float Dt);
    int32 TourTick=0;
    TWeakObjectPtr<class ACameraActor> TourEye;
    /** Choose a visible opponent and aim using the normal controller. */
    ASurvivalBrood* BattleAim(float Dt,int32& Nearby);
    /** Execute a player command through normal keys or combat bindings. */
    void BattleInput(ASurvivalBrood* Subject,int32 Nearby);
    /** Capture consecutive viewport frames until the encounter resolves. */
    void BattleRecord();
    DzVoice::Recorder BattleAudio;
    /** Move each surviving piece once. Failed transfers remain on the fallen actor. */
    void ClaimGear(ASurvivalBrood* Enemy);
    /** Resolve mitigation, wear and impact audio after any successful contact. */
    float HitGear(ASurvivalBrood* Enemy,float Damage,int32 Stress);
    /** Retry nearby loot after freeing backpack space. */
    bool RetryGear();
    TArray<TWeakObjectPtr<class ASurvivalBrood>> ArrowBodies;
    class ASurvivalBrood* NearbyArrowBody()const;
    FString RecoveryPrompt()const;
    bool RetrieveArrows();
    struct FWorldPin {
        TWeakObjectPtr<USceneComponent> Shaft;
        DzRecovery::Batch State;
        double Expires=0;
        double Tail=0;
        FString Place;
    };
    TArray<FWorldPin> WorldPins;
    void PinToWorld(USceneComponent* Support,FVector Point,FString Place);
    void PruneWorldPins();
    int32 NearbyWorldPin()const;
    bool TakeWorldPin(int32 Index);
    void StepWeapon(float Dt,SurvivalInventory::Item W);
    /** Track impact changes for the combat HUD and test log. */
    void GearMessage(const FString& Text);
    TArray<FString> GearHistory;
    double GearUntil=0;
    TArray<TWeakObjectPtr<ASurvivalBrood>> WaitingGear;
    double VoiceOrigin=0;
    int32 BattleTicks=0,BattleFrames=0,BattleTail=0,BattleWarnings=0,BattleSwings=0;
    bool BattleLive=false,BattleWarned=false,BattleShot=false,BattleDone=false;
    TArray<FKey> BattleKeys,PreviousBattleKeys;
    /** Sample the physical controller or the standalone agent's held commands. */
    bool CombatHeld(FKey Key) const;
    /** Rising edge in the selected input stream. */
    bool CombatPressed(FKey Key) const;
    int32 GroundFrame=0;
    TWeakObjectPtr<ASurvivalBrood> MovieFighters[4];
    float MovieEnergy=60;
    /** Recheck frontal reach and sight at the instant a prone kick lands. */
    void TickGroundKick(ASurvivalBrood* Body,ACharacter* Attacker,float Dt,bool Press,float& Energy);
    /** Reject a roll into geometry or across a drop. */
    bool SelectFallRoll(bool PreferRight);
    TWeakObjectPtr<ASurvivalBrood> FallenPlayer,Executioner;
    TWeakObjectPtr<class ACameraActor> FallCamera;
    float DefeatView=0;
    /** Transfer the view and a human body to the physics solver. */
    bool FallFromShield(ASurvivalBrood* Enemy);
    /** Resolve the recovery input and the approaching sword. */
    void TickPlayerFall(float Dt);
    /** Check the attacker's actual reach, bearing and line of sight. */
    DzSword::Target ExecutionTarget(ASurvivalBrood* Enemy)const;
    /** Restore movement, camera and the normal first-person presentation. */
    void EndPlayerFall();
    DzEvade::Motion Evasion;
    DzFoot::Taps DodgeTaps;
    DzFoot::Step AttackStep;
    FVector StepAxis=FVector::ZeroVector;
    DzFoot::Aim StrikeAim;
    DzFoot::Aim ReadStrikeAim() const;
    FVector StrikeForward=FVector::ForwardVector;
    FVector EvadeDirection=FVector::ZeroVector;
    /** Reserve stamina and lock camera-relative movement. */
    void StartEvasion(bool Roll);
    /** Sweep the capsule along the current move. */
    void TickEvasion(float Dt);
    /** Rotate the tucked body about the axis perpendicular to travel. */
    void PoseEvasion(const FTransform& Base);
    FVector SwordForward=FVector::ForwardVector;
    /** Resolve at most one contact per stable pack slot over the visible cut. */
    void SweepSword(bool ShieldContact=false);
    DzBlade::Guard BladeGuard;
    /** Sample the four direction keys shared by guards and attacks. */
    DzFinish::Cut SwordDirection() const;
    /** Update mutually exclusive shield and blade defence. */
    void TickDefense(float Dt);
    /** Match the attack warning to the exact sector used at contact. */
    DzFinish::Cut IncomingSector(const ASurvivalBrood* Enemy) const;
    /** Format a warning for solo and group encounters. */
    FString SectorWarning(const ASurvivalBrood* Enemy) const;
    DzShield::Guard ShieldGuard;
    float ShieldLift=0,MissileLife=0,MissileDamage=0;
    FVector MissileVelocity=FVector::ZeroVector;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> BowCase;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> DrawArrow;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> FlyingArrow;
    SurvivalInventory::Item FiredWith=SurvivalInventory::Item::None;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Missile;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BackQuiver;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> NockedArrow;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> StringTop;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> StringBottom;
    UPROPERTY() TObjectPtr<UStaticMesh> DrawStave;
    UPROPERTY() TObjectPtr<UStaticMesh> RestBow;
    /** Swings the selected tool against a reachable node with a cooldown. */
    void SwingTool();
    /** Creates two test nodes on valid floors when no authored nodes exist. */
    void SpawnHarvestDemo();
    SurvivalHarvest::Tool EquippedTool=SurvivalHarvest::Tool::Hands;
    SurvivalHarvest::SwingGate SwingCooldown;
    SurvivalHarvest::StrokeClock StrokeState;
    TWeakObjectPtr<AActor> StrokeTarget;
    UPROPERTY() TObjectPtr<USceneComponent> ToolRoot;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Chips;
    double StepAngle=0., BobStrength=0., ChipStart=-1.;
    FVector ChipOrigin=FVector::ZeroVector, ChipNormal=FVector::UpVector;
    /** Select a hammer from the utility slot. */
    void EquipHammer();
    /** Advance gait, windup and recovery without accumulating transform drift. */
    void AnimateTools(float Seconds);
    /** Recheck aim, reach and authority when the head reaches the target. */
    void ResolveContact();
    /** Start a bounded, reusable set of cosmetic fragments. */
    void EmitChips(const FHitResult& Hit,bool bStone);
    /** Move fragments on short gravity arcs and hide them at expiry. */
    void AnimateChips();
    /** Traces toward the camera center to collect a usable resource. */
    void Interact();

    /** Whether the sprint key is held. */
    bool bSprintHeld = false;

    /** Camera follow arm. */
    UPROPERTY(VisibleAnywhere, Category="Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;

    /** Perspective camera. */
    UPROPERTY(VisibleAnywhere, Category="Camera")
    TObjectPtr<UCameraComponent> FollowCamera;
};
