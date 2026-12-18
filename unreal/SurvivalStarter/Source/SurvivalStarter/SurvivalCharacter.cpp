#include "SurvivalCharacter.h"
#include "SurvivalGaitComponent.h"
#include "Misc/ConfigCacheIni.h"
#include "Kismet/GameplayStatics.h"
#include "SurvivalCameraZoom.h"
#include "SurvivalVitalsComponent.h"
#include "SurvivalResourceActor.h"
#include "SurvivalHarvestActor.h"
#include "SurvivalBuildActor.h"
#include "SurvivalSceneryActor.h"
#include "SurvivalPreviewActor.h"
#include "SurvivalMentorActor.h"
#include "Engine/TextureRenderTarget2D.h"
#include "DrawDebugHelpers.h"
#include "CollisionShape.h"
#include "EngineUtils.h"
#include "SurvivalInventoryComponent.h"
#include "SurvivalHUD.h"
#include "SurvivalArt.h"
#include "SurvivalHumanoidRuntime.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/InputComponent.h"
#include "Components/SceneComponent.h"
#include "InputCoreTypes.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

/** Creates the player, camera and survival component. */
ASurvivalCharacter::ASurvivalCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates=true;
    Vitals = CreateDefaultSubobject<USurvivalVitalsComponent>(TEXT("Vitals"));
    Inventory = CreateDefaultSubobject<USurvivalInventoryComponent>(TEXT("Inventory"));
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(GetRootComponent());
    TargetCameraDistance = SurvivalCameraZoom::DefaultDistance;
    CameraBoom->TargetArmLength = TargetCameraDistance;
    CameraBoom->bUsePawnControlRotation = true;
    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom);
    FollowCamera->bUsePawnControlRotation = false;
    HumanoidVisual=CreateDefaultSubobject<USurvivalGaitComponent>(TEXT("ExperimentalHumanoid"));
    HumanoidVisual->SetupAttachment(GetRootComponent());
    HumanoidVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HumanoidVisual->SetGenerateOverlapEvents(false);HumanoidVisual->SetCanEverAffectNavigation(false);
    HumanoidVisual->SetVisibility(false);HumanoidVisual->SetComponentTickEnabled(false);
    HumanoidTool=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ExperimentalHumanoidTool"));
    HumanoidTool->SetupAttachment(HumanoidVisual.Get());
    HumanoidTool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HumanoidTool->SetGenerateOverlapEvents(false);HumanoidTool->SetCanEverAffectNavigation(false);
    HumanoidTool->SetVisibility(false);
    ToolRoot=CreateDefaultSubobject<USceneComponent>(TEXT("ToolMotion"));
    ToolRoot->SetupAttachment(FollowCamera);
    OffhandShield=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OffhandShield"));
    OffhandShield->SetupAttachment(FollowCamera.Get());
    OffhandShield->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    OffhandShield->SetGenerateOverlapEvents(false);
    OffhandShield->SetCastShadow(false);
    OffhandShield->SetVisibility(false);
    GripHand=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightGrip"));
    GripSleeve=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Forearm"));
    HeldVisual=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeldEquipmentVisual"));
    HeldFallback=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeldEquipmentFallback"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(Cube.Succeeded()) {HeldVisual->SetStaticMesh(Cube.Object);HeldFallback->SetStaticMesh(Cube.Object);}
    for(UStaticMeshComponent* Visual:{HeldVisual.Get(),HeldFallback.Get(),GripHand.Get(),GripSleeve.Get()}) {
        Visual->SetupAttachment(Visual==GripSleeve.Get()?static_cast<USceneComponent*>(FollowCamera.Get()):ToolRoot.Get());
        Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Visual->SetGenerateOverlapEvents(false);Visual->SetCastShadow(false);
        // This component is shown only by local selection logic; do not rely on view-owner filtering.
        Visual->SetOnlyOwnerSee(false);Visual->SetOwnerNoSee(false);Visual->SetHiddenInGame(false);Visual->SetVisibility(false);
    }
    GetCharacterMovement()->MaxWalkSpeed = SurvivalMovement::WalkSpeed;
    GetCharacterMovement()->MaxWalkSpeedCrouched=SurvivalMovement::CrouchSpeed;
    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch=true;
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;
}

/** Initializes deterministic starter items for the current play session. */
void ASurvivalCharacter::BeginPlay()
{
    Super::BeginPlay();
    StyleConfig(false);
    if(Inventory) {
        Inventory->AddItem(ESurvivalItem::Food,2);
        Inventory->AddItem(ESurvivalItem::Water,2);
        Inventory->GrantStarterTools();
        Inventory->BeginStory();
        Inventory->SetNotice(TEXT("Find the mentor | J journal | F9 sandbox"));
    }
    SpawnHarvestDemo();
    SpawnMentor();
    if(GetWorld() && HasAuthority()) {
        bool Exists=false; for(TActorIterator<ASurvivalSceneryActor> It(GetWorld()); It; ++It) {Exists=true;break;}
        if(!Exists) GetWorld()->SpawnActor<ASurvivalSceneryActor>(GetActorLocation(),FRotator::ZeroRotator);
    }
    StartCreator();
}

/** Retry from Tick if possession happens after BeginPlay. */
void ASurvivalCharacter::StartCreator()
{
    if(bStyleStarted || GetNetMode()!=NM_Standalone || !Cast<APlayerController>(Controller)) return;
    ToggleStyle();
    if(StyleRow<0) return;
    bStyleStarted=true;
    bStartingStyle=true;
    bStylePaused=!UGameplayStatics::IsGamePaused(this) && UGameplayStatics::SetGamePaused(this,true);
}

/** Save before restoring movement and the game input mode. */
void ASurvivalCharacter::EnterWorld()
{
    if(!bStartingStyle) return;
    StyleConfig(true);
    StyleRow=-1;
    bPortrait=false;
    bStartingStyle=false;
    ToggleInventory();
    if(bStylePaused) UGameplayStatics::SetGamePaused(this,false);
    bStylePaused=false;
}

/** Registers movement, mouse, sprint, and interaction bindings. */
void ASurvivalCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    PlayerInputComponent->BindKey(EKeys::F10,IE_Pressed,this,&ASurvivalCharacter::ToggleHumanoid);
    PlayerInputComponent->BindKey(EKeys::F5,IE_Pressed,this,&ASurvivalCharacter::SaveWorld);
    PlayerInputComponent->BindKey(EKeys::F6,IE_Pressed,this,&ASurvivalCharacter::LoadWorld).bExecuteWhenPaused=true;
    PlayerInputComponent->BindKey(EKeys::Home,IE_Pressed,this,&ASurvivalCharacter::ImportLegacy).bExecuteWhenPaused=true;
    PlayerInputComponent->BindKey(EKeys::F2,IE_Pressed,this,&ASurvivalCharacter::ToggleTown);
    PlayerInputComponent->BindKey(EKeys::F3,IE_Pressed,this,&ASurvivalCharacter::NextTown);
    PlayerInputComponent->BindKey(EKeys::F4,IE_Pressed,this,&ASurvivalCharacter::NextGoods);
    PlayerInputComponent->BindKey(EKeys::F7,IE_Pressed,this,&ASurvivalCharacter::UseTown);
    PlayerInputComponent->BindKey(EKeys::Enter,IE_Pressed,this,&ASurvivalCharacter::EnterWorld).bExecuteWhenPaused=true;
    PlayerInputComponent->BindKey(EKeys::P,IE_Pressed,this,&ASurvivalCharacter::ToggleStyle);
    PlayerInputComponent->BindKey(EKeys::Z,IE_Pressed,this,&ASurvivalCharacter::TogglePortrait).bExecuteWhenPaused=true;
    PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &ASurvivalCharacter::MoveForward);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &ASurvivalCharacter::MoveRight);
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &ASurvivalCharacter::LookYaw);
    PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &ASurvivalCharacter::LookPitch);
    PlayerInputComponent->BindAxis(TEXT("CameraZoom"), this, &ASurvivalCharacter::ZoomCamera);
    PlayerInputComponent->BindAction(TEXT("Crouch"), IE_Pressed, this, &ASurvivalCharacter::StartCrouch);
    PlayerInputComponent->BindAction(TEXT("Crouch"), IE_Released, this, &ASurvivalCharacter::StopCrouch);
    PlayerInputComponent->BindAction(TEXT("RotatePreview"), IE_Pressed, this, &ASurvivalCharacter::RotatePreview).bExecuteWhenPaused=true;
    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &ASurvivalCharacter::StartSprint);
    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &ASurvivalCharacter::StopSprint);
    PlayerInputComponent->BindAction(TEXT("Interact"), IE_Pressed, this, &ASurvivalCharacter::Interact);
    PlayerInputComponent->BindAction(TEXT("Jump"), IE_Pressed, this, &ASurvivalCharacter::TryJump);
    PlayerInputComponent->BindAction(TEXT("Jump"), IE_Released, this, &ACharacter::StopJumping);
    PlayerInputComponent->BindAction(TEXT("QuestJournal"), IE_Pressed, this, &ASurvivalCharacter::ToggleJournal);
    PlayerInputComponent->BindAction(TEXT("QuestSandbox"), IE_Pressed, this, &ASurvivalCharacter::EnableSandbox);
    PlayerInputComponent->BindAction(TEXT("Inventory"), IE_Pressed, this, &ASurvivalCharacter::ToggleInventory);
    PlayerInputComponent->BindAction(TEXT("InventoryLeft"), IE_Pressed, this, &ASurvivalCharacter::SelectLeft).bExecuteWhenPaused=true;
    PlayerInputComponent->BindAction(TEXT("InventoryRight"), IE_Pressed, this, &ASurvivalCharacter::SelectRight).bExecuteWhenPaused=true;
    PlayerInputComponent->BindAction(TEXT("InventoryUp"), IE_Pressed, this, &ASurvivalCharacter::SelectUp).bExecuteWhenPaused=true;
    PlayerInputComponent->BindAction(TEXT("InventoryDown"), IE_Pressed, this, &ASurvivalCharacter::SelectDown).bExecuteWhenPaused=true;
    PlayerInputComponent->BindKey(EKeys::K,IE_Pressed,this,&ASurvivalCharacter::OpenArmory);
    PlayerInputComponent->BindKey(EKeys::Nine,IE_Pressed,this,&ASurvivalCharacter::EquipHammer);
    PlayerInputComponent->BindAction(TEXT("Slot1"), IE_Pressed, this, &ASurvivalCharacter::SelectOne);
    PlayerInputComponent->BindAction(TEXT("Slot2"), IE_Pressed, this, &ASurvivalCharacter::SelectTwo);
    PlayerInputComponent->BindAction(TEXT("Slot3"), IE_Pressed, this, &ASurvivalCharacter::SelectThree);
    PlayerInputComponent->BindAction(TEXT("Slot4"), IE_Pressed, this, &ASurvivalCharacter::SelectFour);
    PlayerInputComponent->BindAction(TEXT("UseItem"), IE_Pressed, this, &ASurvivalCharacter::UseSelected);
    PlayerInputComponent->BindAction(TEXT("DropItem"), IE_Pressed, this, &ASurvivalCharacter::DropOne);
    PlayerInputComponent->BindAction(TEXT("DropStack"), IE_Pressed, this, &ASurvivalCharacter::DropStack);
    PlayerInputComponent->BindAction(TEXT("MoveItem"), IE_Pressed, this, &ASurvivalCharacter::MarkOrMove);
    PlayerInputComponent->BindAction(TEXT("SplitItem"), IE_Pressed, this, &ASurvivalCharacter::SplitSelected);
    PlayerInputComponent->BindAction(TEXT("EquipAxe"), IE_Pressed, this, &ASurvivalCharacter::EquipAxe);
    PlayerInputComponent->BindAction(TEXT("EquipPickaxe"), IE_Pressed, this, &ASurvivalCharacter::EquipPickaxe);
    PlayerInputComponent->BindAction(TEXT("EquipWeapon"), IE_Pressed, this, &ASurvivalCharacter::EquipWeapon);
    PlayerInputComponent->BindAction(TEXT("EquipBackupWeapon"), IE_Pressed, this, &ASurvivalCharacter::EquipBackupWeapon);
    PlayerInputComponent->BindAction(TEXT("EquipHands"), IE_Pressed, this, &ASurvivalCharacter::EquipHands);
    PlayerInputComponent->BindAction(TEXT("ToggleBuild"), IE_Pressed, this, &ASurvivalCharacter::ToggleBuild);
    PlayerInputComponent->BindAction(TEXT("NextBuild"), IE_Pressed, this, &ASurvivalCharacter::NextBuild);
    PlayerInputComponent->BindAction(TEXT("RotateBuild"), IE_Pressed, this, &ASurvivalCharacter::RotateBuild);
    PlayerInputComponent->BindAction(TEXT("DemolishBuild"), IE_Pressed, this, &ASurvivalCharacter::DemolishBuild);
    PlayerInputComponent->BindAction(TEXT("InventoryClick"), IE_Pressed, this, &ASurvivalCharacter::InventoryClick).bExecuteWhenPaused=true;
    PlayerInputComponent->BindAction(TEXT("InventoryUnequipClick"), IE_Pressed, this, &ASurvivalCharacter::InventoryUnequipClick);
}

/** Applies sprint movement speed only if the energy system permits it. */
void ASurvivalCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    SyncOwner(DeltaSeconds);
    if(!bStyleStarted) StartCreator();
    if(bStartingStyle) return;
    UpdateCameraZoom(DeltaSeconds);
    UpdateHumanoid();
    UpdateHeldVisual();
    AnimateTools(DeltaSeconds);
    TrackWrist();
    ContinueGathering();
    AnimateChips();
    if(bBuildMode && !bInventoryOpen) DrawBuildPreview();
    const bool bActiveSprint=SurvivalMovement::CanSprint(bSprintHeld,bCrouchHeld,bIsCrouched,bInventoryOpen,Vitals && Vitals->CanSprint(),GetVelocity().SizeSquared2D()>25.f);
    if (Vitals) Vitals->SetWantsSprint(bActiveSprint);
    GetCharacterMovement()->MaxWalkSpeed = bActiveSprint ? SurvivalMovement::SprintSpeed : SurvivalMovement::WalkSpeed;
}

/** Projects camera direction onto the ground for forward movement. */
void ASurvivalCharacter::MoveForward(float Value)
{
    if (bInventoryOpen || !Controller || FMath::IsNearlyZero(Value)) return;
    const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Value);
}

/** Projects camera direction onto the ground for sideways movement. */
void ASurvivalCharacter::MoveRight(float Value)
{
    if (bInventoryOpen || !Controller || FMath::IsNearlyZero(Value)) return;
    const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Value);
}

/** Maps wheel movement to a bounded camera distance. */
void ASurvivalCharacter::ZoomCamera(float Value)
{
    if(bInventoryOpen) return;
    TargetCameraDistance = SurvivalCameraZoom::ApplyWheel(TargetCameraDistance, Value);
}

/** Interpolates the spring arm without changing its collision behavior. */
void ASurvivalCharacter::UpdateCameraZoom(float DeltaSeconds)
{
    if (CameraBoom)
    {
        float Distance=10000.f;
        for(TActorIterator<ASurvivalSceneryActor> It(GetWorld()); It; ++It)
            Distance=FMath::Min(Distance,It->DoorDistance(GetActorLocation()));
        const float Arm=CameraBoom->TargetArmLength;
        CameraBoom->TargetArmLength=Distance<425.f || Arm<SurvivalCameraZoom::MinDistance
            ? SurvivalCameraZoom::DoorAdvance(Arm,TargetCameraDistance,Distance,DeltaSeconds)
            : SurvivalCameraZoom::Advance(Arm,TargetCameraDistance,DeltaSeconds);
    }
}

/** Remembers that sprinting is requested by the player. */
void ASurvivalCharacter::StartSprint() { if(!bInventoryOpen && !bCrouchHeld && !bIsCrouched) bSprintHeld = true; }

/** Resets sprint input when its key is released. */
void ASurvivalCharacter::StopSprint() { bSprintHeld = false; }

/** Returns the nearest visible interaction target, independent of camera zoom. */
AActor* ASurvivalCharacter::FindInteractionTarget(FHitResult* OutHit) const
{
    if(!GetWorld() || !FollowCamera) return nullptr;
    const FVector Origin=FollowCamera->GetComponentLocation();
    const FVector End=Origin+FollowCamera->GetForwardVector()*(FVector::Dist(Origin,GetActorLocation())+InteractionReach);
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(SurvivalInteraction),false,this);
    if(!GetWorld()->LineTraceSingleByChannel(Hit,Origin,End,ECC_Visibility,Params) ||
       FVector::DistSquared(Hit.ImpactPoint,GetActorLocation())>FMath::Square(InteractionReach)) return nullptr;
    if(OutHit) *OutHit=Hit;
    return Hit.GetActor();
}

/** Collects ordinary pickups or the intact materials from a harvest node. */
void ASurvivalCharacter::Interact()
{
    if(ForwardIntent(DzWorld::Intent::Interact)) return;
    if(bInventoryOpen || !Inventory || !Vitals || Vitals->GetVitals().Health<=0.f) return;
    AActor* Target=FindInteractionTarget();
    if(auto* Door=Cast<ASurvivalBuildActor>(Target); Door && Door->GetPiece()==SurvivalBuild::Piece::Door && HasAuthority()){
        Door->AddActorWorldRotation(FRotator(0,90,0));return;
    }
    if(auto* Node=Cast<ASurvivalHarvestActor>(Target)) {
        const auto Before=Inventory->GetStory().GetStage();
        const FString Message=Node->Collect(*Inventory);
        if(Inventory->GetStory().GetStage()==Before) Inventory->SetNotice(Message);
    } else if(auto* Resource=Cast<ASurvivalResourceActor>(Target)) Resource->Collect(Inventory);
    else if(Cast<ASurvivalMentorActor>(Target) || FindNearbyMentor()) Inventory->TalkToMentor();
}

/** Selects the equipped axe, never granting a virtual tool. */
void ASurvivalCharacter::EquipAxe()
{
    if(bInventoryOpen || !Inventory) return;
    if(Inventory->GetWorn(static_cast<int>(SurvivalEquipment::Slot::Axe))==ESurvivalItem::StoneAxe) {
        ActiveWeaponSlot=-1; EquippedTool=SurvivalHarvest::Tool::Axe;
    } else Inventory->SetNotice(TEXT("Equip an axe first"));
}
/** Selects the equipped mining tool. */
void ASurvivalCharacter::EquipPickaxe()
{
    if(bInventoryOpen || !Inventory) return;
    if(Inventory->GetWorn(static_cast<int>(SurvivalEquipment::Slot::Pickaxe))==ESurvivalItem::StonePickaxe) {
        ActiveWeaponSlot=-1; EquippedTool=SurvivalHarvest::Tool::Pickaxe;
    } else Inventory->SetNotice(TEXT("Equip a pickaxe first"));
}
/** Selects empty hands and clears weapon selection. */
void ASurvivalCharacter::EquipHands()
{
    if(!bInventoryOpen) {ActiveWeaponSlot=-1; EquippedTool=SurvivalHarvest::Tool::Hands;}
}
/** Selects the actual weapon equipment; combat damage is a later system. */
void ASurvivalCharacter::EquipWeapon()
{
    SelectWeaponSlot(static_cast<int>(SurvivalEquipment::Slot::Weapon));
}
/** Selects the second weapon without implicitly moving inventory items. */
void ASurvivalCharacter::EquipBackupWeapon()
{
    SelectWeaponSlot(static_cast<int>(SurvivalEquipment::Slot::BackupWeapon));
}
/** Validates the requested weapon slot at selection time. */
void ASurvivalCharacter::SelectWeaponSlot(int32 Slot)
{
    if(bInventoryOpen || !Inventory) return;
    if(Inventory->GetWorn(Slot)!=ESurvivalItem::None) {
        ActiveWeaponSlot=Slot; EquippedTool=SurvivalHarvest::Tool::Hands;
    } else Inventory->SetNotice(TEXT("Equip a weapon first"));
}
/** Validates the selected tool against current equipment, including after unequip. */
SurvivalHarvest::Tool ASurvivalCharacter::ActiveHarvestTool() const
{
    if(!Inventory || ActiveWeaponSlot>=0) return SurvivalHarvest::Tool::Hands;
    if(EquippedTool==SurvivalHarvest::Tool::Hammer &&
        Inventory->GetWorn(static_cast<int>(SurvivalEquipment::Slot::Utility))==ESurvivalItem::StoneHammer) return EquippedTool;
    if(EquippedTool==SurvivalHarvest::Tool::Axe &&
        Inventory->GetWorn(static_cast<int>(SurvivalEquipment::Slot::Axe))==ESurvivalItem::StoneAxe) return EquippedTool;
    if(EquippedTool==SurvivalHarvest::Tool::Pickaxe &&
        Inventory->GetWorn(static_cast<int>(SurvivalEquipment::Slot::Pickaxe))==ESurvivalItem::StonePickaxe) return EquippedTool;
    return SurvivalHarvest::Tool::Hands;
}
/** Displays the selected item without altering hit traces, inventory or collision. */
void ASurvivalCharacter::UpdateHeldVisual()
{
    if(!HeldVisual || !HeldFallback || !Inventory || !Vitals) return;
    const auto Type=Inventory->GetActiveVisualItem(ActiveWeaponSlot,EquippedTool);
    const bool Visible=IsLocallyControlled() && !bHumanoidVisible && !bInventoryOpen && !bBuildMode && Vitals->GetVitals().Health>0.f && Type!=ESurvivalItem::None;
    const int32 ID=static_cast<int32>(Type);
    const bool ShowShield=Visible && SurvivalEquipmentVisual::AllowsShield(static_cast<SurvivalInventory::Item>(Type)) &&
        Inventory->GetWorn(static_cast<int>(SurvivalEquipment::Slot::Shield))==ESurvivalItem::WoodenShield;
    if(ShowShield!=bShieldShown) {
        bShieldShown=ShowShield;
        OffhandShield->SetVisibility(ShowShield && SurvivalArt::ApplyEquipment(*OffhandShield,
            SurvivalInventory::Item::WoodenShield,FVector(72,-50,-32),FRotator(-9,24,0),1.,true));
    }
    if(LastVisualItem==ID && bLastVisualVisible==Visible) return;
    LastVisualItem=ID;bLastVisualVisible=Visible;
    HeldVisual->SetVisibility(false);HeldFallback->SetVisibility(false);
    GripHand->SetVisibility(false);GripSleeve->SetVisibility(false);
    if(!Visible) return;
    const auto Item=static_cast<SurvivalInventory::Item>(Type);
    // Keep tool proportions independent of the smaller inventory preview.
    const auto View=SurvivalEquipmentVisual::HeldPose(Item);
    const FVector Center(View.X,View.Y,View.Z);
    const FRotator Pose(View.Pitch,View.Yaw,View.Roll);
    if(SurvivalArt::ApplyEquipment(*HeldVisual,Item,Center,Pose,1.,true)) {
        HeldVisual->SetVisibility(true);
        if(SurvivalArt::FitGrip(*GripHand,*GripSleeve,*HeldVisual,Item)) {
            GripHand->SetVisibility(true);
            GripSleeve->SetVisibility(true);
        }
        UE_LOG(LogTemp,Display,TEXT("SurvivalEquipment: selected %s, imported static mesh component enabled"),*USurvivalInventoryComponent::ItemName(Type));
        return;
    }
    // Readable two-part placeholder if the optional import has failed.
    HeldFallback->SetRelativeLocation(Center);
    HeldFallback->SetRelativeRotation(Pose);
    HeldFallback->SetRelativeScale3D(FVector(.045,.045,.45));
    SurvivalArt::Apply(*HeldFallback,TEXT("Timber"));
    HeldFallback->SetVisibility(true);
    HeldVisual->SetStaticMesh(HeldFallback->GetStaticMesh());
    HeldVisual->SetRelativeLocation(Center+FVector(0,0,20));
    HeldVisual->SetRelativeRotation(Pose);
    HeldVisual->SetRelativeScale3D(FVector(.12,.22,.11));
    SurvivalArt::Apply(*HeldVisual,TEXT("Stone"));
    HeldVisual->SetVisibility(true);
    UE_LOG(LogTemp,Warning,TEXT("SurvivalEquipment: selected %s, using primitive fallback; check EquipmentImport.log"),*USurvivalInventoryComponent::ItemName(Type));
}

/** Exposes the selected and still-equipped item in readable form. */
FString ASurvivalCharacter::GetToolName() const
{
    const auto Current=Inventory?Inventory->GetActiveVisualItem(ActiveWeaponSlot,EquippedTool):ESurvivalItem::None;
    if(Current!=ESurvivalItem::None) return USurvivalInventoryComponent::ItemName(Current);
    return TEXT("Hands");
}
/** Returns the targeted resource's current state for the HUD. */
FString ASurvivalCharacter::GetHarvestPrompt() const
{
    AActor* Focus=FindInteractionTarget();
    if(auto* Node=Cast<ASurvivalHarvestActor>(Focus)) return Node->Describe();
    if(auto* Drop=Cast<ASurvivalResourceActor>(Focus)) {
        const auto Type=Drop->ItemType!=ESurvivalItem::None?Drop->ItemType:
            (Drop->WaterRestore>0.f && Drop->FoodRestore<=0.f?ESurvivalItem::Water:ESurvivalItem::Food);
        return FString::Printf(TEXT("[E] Pick up %d x %s"),Drop->Quantity,*USurvivalInventoryComponent::ItemName(Type));
    }
    if(FindNearbyMentor()) return TEXT("E - Talk to mentor");
    return FString();
}
/** The original swing interval is enforced across all resource nodes. */
void ASurvivalCharacter::SwingTool()
{
    if(!HasAuthority()){
        if(GetWorld() && SwingCooldown.Try(GetWorld()->GetTimeSeconds())) ForwardIntent(DzWorld::Intent::Swing,static_cast<int32>(ActiveHarvestTool()));
        return;
    }
    if(bInventoryOpen || !HasAuthority() || !GetWorld() || !Inventory || !Vitals || Vitals->GetVitals().Health<=0.f) return;
    if(ActiveWeaponSlot>=0 && Inventory->GetWorn(ActiveWeaponSlot)!=ESurvivalItem::None) {
        if(bHumanoidMode) PreviewHumanoidAction(SurvivalHumanoid::Direction::RightToLeft);
        else Inventory->SetNotice(TEXT("Weapon equipped - combat not implemented yet"));
        return;
    }
    const auto Tool=ActiveHarvestTool();
    auto* Node=Cast<ASurvivalHarvestActor>(FindInteractionTarget());
    if(Tool==SurvivalHarvest::Tool::Hands) {
        if(Node) Inventory->SetNotice(Node->bRock?TEXT("Select pickaxe (6)"):TEXT("Select axe (5)"));
        return;
    }
    const double Now=GetWorld()->GetTimeSeconds();
    if(StrokeState.Pending || !SwingCooldown.Try(Now)) return;
    StrokeTarget=Node;
    StrokeState.Begin(Tool,Now);
}

/** Places test nodes beside the spawn without modifying authored map assets. */
void ASurvivalCharacter::SpawnHarvestDemo()
{
    UWorld* World=GetWorld();
    if(!World || !HasAuthority()) return;
    for(TActorIterator<ASurvivalHarvestActor> It(World); It; ++It) return;
    const FVector Forward=GetActorForwardVector();
    const FVector Right=GetActorRightVector();
    for(int32 I=0;I<5;++I) {
        const FVector Site=GetActorLocation()+Forward*(I<2?350.f:620.f)+Right*(I==4?-430.f:I%2==0?-180.f:180.f);
        FHitResult Floor;
        FCollisionQueryParams Params(SCENE_QUERY_STAT(HarvestDemo),false,this);
        if(!World->LineTraceSingleByChannel(Floor,Site+FVector(0,0,180),Site-FVector(0,0,450),ECC_Visibility,Params) || Floor.ImpactNormal.Z<.65f) continue;
        const FTransform Transform(FRotator::ZeroRotator,Floor.ImpactPoint+FVector(0,0,2));
        auto* Node=World->SpawnActorDeferred<ASurvivalHarvestActor>(ASurvivalHarvestActor::StaticClass(),Transform,this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if(Node) {Node->bRock=I!=0 && I!=4; Node->Mineral=I==2?1:I==3?2:0; Node->FinishSpawning(Transform);}
    }
}

/** Finds or places the story mentor next to the initial area without editing the map. */
void ASurvivalCharacter::SpawnMentor()
{
    auto* World=GetWorld();
    if(!World || !HasAuthority()) return;
    for(TActorIterator<ASurvivalMentorActor> It(World);It;++It) return;
    const FVector Origin=GetActorLocation(),Forward=GetActorForwardVector(),Right=GetActorRightVector();
    for(const FVector Offset:{Right*260.f+Forward*80.f,-Right*260.f+Forward*80.f,-Forward*300.f}) {
        FHitResult Floor; FCollisionQueryParams Params(SCENE_QUERY_STAT(MentorGround),false,this);
        const FVector Site=Origin+Offset;
        if(!World->LineTraceSingleByChannel(Floor,Site+FVector(0,0,200),Site-FVector(0,0,500),ECC_Visibility,Params) ||
            Floor.ImpactNormal.Z<.7f || Cast<ASurvivalHarvestActor>(Floor.GetActor())) continue;
        const FVector Position=Floor.ImpactPoint+FVector(0,0,1);
        if(World->SpawnActor<ASurvivalMentorActor>(Position,FRotator(0,(Origin-Position).Rotation().Yaw,0))) return;
    }
}

/** Reports the nearest mentor, even when outside direct interaction reach. */
bool ASurvivalCharacter::GetMentorLocation(FVector& Location) const
{
    if(!GetWorld()) return false;
    double Best=1.e30; bool Found=false;
    for(TActorIterator<ASurvivalMentorActor> It(GetWorld());It;++It) {
        const double Distance=FVector::DistSquared(GetActorLocation(),It->GetActorLocation());
        if(Distance<Best) {Best=Distance;Location=It->GetActorLocation();Found=true;}
    }
    return Found;
}

/** Nearby talk is allowed only with clear line of sight; resources still take priority. */
ASurvivalMentorActor* ASurvivalCharacter::FindNearbyMentor() const
{
    if(!GetWorld()) return nullptr;
    for(TActorIterator<ASurvivalMentorActor> It(GetWorld());It;++It) {
        if(FVector::DistSquared(GetActorLocation(),It->GetActorLocation()+FVector(0,0,75))>FMath::Square(200.)) continue;
        FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(MentorTalk),false,this);
        const FVector Target=It->GetActorLocation()+FVector(0,0,75);
        if(!GetWorld()->LineTraceSingleByChannel(Hit,GetActorLocation(),Target,ECC_Visibility,Params) || Hit.GetActor()==*It) return *It;
    }
    return nullptr;
}

/** The journal overlays the right side while the game continues in real time. */
void ASurvivalCharacter::ToggleJournal()
{
    if(bInventoryOpen) ToggleInventory();
    bJournalOpen=!bJournalOpen;
}

/** Restrict free supplies to the living authoritative pawn. */
void ASurvivalCharacter::OpenArmory()
{
    if(GetNetMode()!=NM_Standalone) return;
    if(StyleRow>=0) return;
    if(!HasAuthority() || !Inventory || !Vitals || Vitals->GetVitals().Health<=0.f) return;
    Inventory->RequestArsenal();
    if(bInventoryOpen) RefreshPreview();
}

/** Switches to session-only free test mode; restart Play for a fresh story. */
void ASurvivalCharacter::EnableSandbox()
{
    if(GetNetMode()!=NM_Standalone) return;
    if(StyleRow>=0) return;
    if(Inventory) Inventory->EnterSandbox();
}

/** Switches input focus and mouse visibility for backpack navigation. */
void ASurvivalCharacter::ToggleInventory()
{
    if(bStartingStyle) return;
    if(StyleRow>=0) {Appearance=PreviousStyle;StyleRow=-1;bPortrait=false;}
    bInventoryOpen=!bInventoryOpen;
    if(bInventoryOpen) {HeldNode.Reset();bBuildMode=false;bJournalOpen=false;}
    bSprintHeld=false;
    StopJumping();
    if(bInventoryOpen) {GetCharacterMovement()->StopMovementImmediately(); RefreshPreview();}
    else ClosePreview();
    if(auto* PC=Cast<APlayerController>(Controller)) {
        PC->bShowMouseCursor=bInventoryOpen;
        if(bInventoryOpen) { FInputModeGameAndUI Mode; Mode.SetHideCursorDuringCapture(false); Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock); PC->SetInputMode(Mode); }
        else { PC->SetInputMode(FInputModeGameOnly()); MarkedSlot=-1; if(SelectedSlot>=4) SelectedSlot=0; }
    }
}

/** Selects valid indices only. */
void ASurvivalCharacter::SelectSlot(int32 Index) { if(Index>=0 && Index<SurvivalInventory::Slots) SelectedSlot=Index; }
/** Navigation wraps across grid slots while the panel is open. */
/** Retain inventory/creator arrows; outside UI use only the opt-in cosmetic motion preview. */
void ASurvivalCharacter::SelectLeft() { if(StyleRow>=0) {EditStyle(0,-1);return;} if(bInventoryOpen) SelectSlot((SelectedSlot+11)%12); else PreviewHumanoidAction(SurvivalHumanoid::Direction::RightToLeft); }
/** Moves the grid selection right. */
/** Retain inventory/creator arrows; outside UI use only the opt-in cosmetic motion preview. */
void ASurvivalCharacter::SelectRight() { if(StyleRow>=0) {EditStyle(0,1);return;} if(bInventoryOpen) SelectSlot((SelectedSlot+1)%12); else PreviewHumanoidAction(SurvivalHumanoid::Direction::LeftToRight); }
/** Moves the grid selection up by one row. */
/** Retain inventory/creator arrows; outside UI use only the opt-in cosmetic motion preview. */
void ASurvivalCharacter::SelectUp() { if(StyleRow>=0) {EditStyle(-1,0);return;} if(bInventoryOpen) SelectSlot((SelectedSlot+8)%12); else PreviewHumanoidAction(SurvivalHumanoid::Direction::Up); }
/** Moves the grid selection down by one row. */
/** Retain inventory/creator arrows; outside UI use only the opt-in cosmetic motion preview. */
void ASurvivalCharacter::SelectDown() { if(StyleRow>=0) {EditStyle(1,0);return;} if(bInventoryOpen) SelectSlot((SelectedSlot+4)%12); else PreviewHumanoidAction(SurvivalHumanoid::Direction::Down); }
/** Quick slot one. */
void ASurvivalCharacter::SelectOne() { SelectSlot(0); }
/** Quick slot two. */
void ASurvivalCharacter::SelectTwo() { SelectSlot(1); }
/** Quick slot three. */
void ASurvivalCharacter::SelectThree() { SelectSlot(2); }
/** Quick slot four. */
void ASurvivalCharacter::SelectFour() { SelectSlot(3); }

/** Uses the selected consumable, including from the quick bar. */
void ASurvivalCharacter::UseSelected()
{
    if(ForwardIntent(DzWorld::Intent::Use,SelectedSlot,bInventoryOpen?1:0)) return;
    if(StyleRow>=0) return;
    if(!Inventory || !Vitals || Vitals->GetVitals().Health<=0.f) return;
    if(bInventoryOpen && SurvivalEquipment::EquipmentSlot(Inventory->GetSlot(SelectedSlot).Type)!=SurvivalEquipment::Slot::Count) {
        if(Inventory->Equip(SelectedSlot)) RefreshPreview();
        return;
    }
    const auto Item=Inventory->GetSlot(SelectedSlot).Type;
    if(Inventory->UseItem(SelectedSlot,Vitals) && bHumanoidMode && !bInventoryOpen) {
        const auto Visual=SurvivalHumanoid::Action(Item,SurvivalHumanoid::Direction::Down);
        if(Visual==SurvivalHumanoid::Clip::Eat || Visual==SurvivalHumanoid::Clip::Drink)
            StartHumanoidDemo(Visual);
    }
}
/** Drops a single unit. */
void ASurvivalCharacter::DropOne() { if(bInventoryOpen) DropSelected(false); }
/** Drops the entire selected stack. */
void ASurvivalCharacter::DropStack() { if(bInventoryOpen) DropSelected(true); }

/** Finds floor ahead, creates the exact pickup, then removes the stack quantity. */
void ASurvivalCharacter::DropSelected(bool bWholeStack)
{
    if(ForwardIntent(DzWorld::Intent::Drop,SelectedSlot,bWholeStack?1:0)) return;
    if(StyleRow>=0) return;
    if(!Inventory || !GetWorld()) return;
    const auto Stack=Inventory->GetSlot(SelectedSlot);
    if(Stack.Count<=0) { Inventory->SetNotice(TEXT("Empty slot")); return; }
    const int32 Quantity=bWholeStack?Stack.Count:1;
    const FVector Ahead=GetActorLocation()+GetActorForwardVector()*95.f;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(InventoryDrop),false,this);
    FHitResult Floor;
    if(!GetWorld()->LineTraceSingleByChannel(Floor,Ahead+FVector(0,0,50),Ahead-FVector(0,0,180),ECC_Visibility,Params)) {
        Inventory->SetNotice(TEXT("No floor to drop item")); return;
    }
    const FVector Location=Floor.ImpactPoint+FVector(0,0,25);
    FHitResult Obstacle;
    if(GetWorld()->LineTraceSingleByChannel(Obstacle,GetActorLocation(),Location,ECC_Visibility,Params)) {
        Inventory->SetNotice(TEXT("Drop path blocked")); return;
    }
    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Pickup=GetWorld()->SpawnActor<ASurvivalResourceActor>(ASurvivalResourceActor::StaticClass(),Location,FRotator::ZeroRotator,SpawnParams);
    if(!IsValid(Pickup)) { Inventory->SetNotice(TEXT("Drop failed")); return; }
    Pickup->ItemType=static_cast<ESurvivalItem>(Stack.Type);
    Pickup->Quantity=Quantity;
    Pickup->RefreshAppearance();
    if(!Inventory->RemoveItem(SelectedSlot,Quantity)) { Pickup->Destroy(); return; }
    Inventory->SetNotice(FString::Printf(TEXT("Dropped %d x %s"),Quantity,*USurvivalInventoryComponent::ItemName(Pickup->ItemType)));
}

/** First press marks a stack; second moves it or cancels the mark. */
void ASurvivalCharacter::MarkOrMove()
{
    if(StyleRow>=0) return;
    if(!bInventoryOpen || !Inventory) return;
    if(MarkedSlot<0) {
        if(Inventory->GetSlot(SelectedSlot).Count>0) { MarkedSlot=SelectedSlot; Inventory->SetNotice(TEXT("Choose destination and press M")); }
    } else {
        if(MarkedSlot!=SelectedSlot) {if(!ForwardIntent(DzWorld::Intent::Move,MarkedSlot,SelectedSlot)) Inventory->MoveItem(MarkedSlot,SelectedSlot);}
        else Inventory->SetNotice(TEXT("Move cancelled"));
        MarkedSlot=-1;
    }
}

/** Selects a visible inventory cell by clicking on the Canvas HUD. */
void ASurvivalCharacter::InventoryClick()
{
    if(!bInventoryOpen) {
        if(bBuildMode) PlaceBuild();
        else {
            HeldNode=Cast<ASurvivalHarvestActor>(FindInteractionTarget());
            SwingTool();
        }
        return;
    }
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC) return;
    auto* HUD=Cast<ASurvivalHUD>(PC->GetHUD());
    float X=0.f,Y=0.f;
    if(!HUD || !PC->GetMousePosition(X,Y)) return;
    if(!Inventory || !Vitals || Vitals->GetVitals().Health<=0.f) return;
    if(StyleRow>=0) {
        const int32 Row=HUD->StyleAt(X,Y);
        if(Row>=0) {StyleRow=Row;EditStyle(0,HUD->StyleDirection(X));}
        else if(HUD->IsPreviewAt(X,Y)) RotatePreview();
        return;
    }
    if(HUD->ChangeRecipePageAt(X,Y)) return;
    const int32 Recipe=HUD->RecipeAt(X,Y);
    if(Recipe>=0) {
        if(PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::RightControl)) {
            HUD->ToggleTracked(Recipe);
            return;
        }
        MarkedSlot=-1;
        const int32 Batch=(PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::RightShift))?5:1;
        if(!ForwardIntent(DzWorld::Intent::Craft,Recipe,Batch)) Inventory->Craft(Recipe,Batch);
        return;
    }
    if(HUD->MergeAt(X,Y)) {MarkedSlot=-1;if(!ForwardIntent(DzWorld::Intent::Merge)) Inventory->MergeBackpack();return;}
    const int32 Target=HUD->EquipmentSlotAt(X,Y);
    if(Target>=0) {
        const auto Stack=Inventory->GetSlot(SelectedSlot);
        const auto Existing=Inventory->GetWorn(Target);
        switch(SurvivalEquipment::ActionForClick(Stack,static_cast<SurvivalInventory::Item>(Existing),static_cast<SurvivalEquipment::Slot>(Target))) {
            case SurvivalEquipment::ClickAction::Equip:
                if(!ForwardIntent(DzWorld::Intent::Equip,SelectedSlot,Target) && Inventory->EquipTo(SelectedSlot,Target)) RefreshPreview(); break;
            case SurvivalEquipment::ClickAction::Unequip:
                if(!ForwardIntent(DzWorld::Intent::Remove,Target) && Inventory->Unequip(Target)) RefreshPreview(); break;
            default: Inventory->SetNotice(TEXT("Select compatible item, then click equipment slot")); break;
        }
        return;
    }
    if(HUD->IsPreviewAt(X,Y)) {RotatePreview();return;}
    SelectSlot(HUD->InventorySlotAt(X,Y));
}
/** Right-click studies an eligible recipe or unequips an occupied equipment slot. */
void ASurvivalCharacter::InventoryUnequipClick()
{
    if(StyleRow>=0) return;
    if(!bInventoryOpen || !Inventory || !Vitals || Vitals->GetVitals().Health<=0.f) return;
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC) return;
    auto* HUD=Cast<ASurvivalHUD>(PC->GetHUD());
    float X=0.f,Y=0.f;
    if(!HUD || !PC->GetMousePosition(X,Y)) return;
    const int32 Target=HUD->EquipmentSlotAt(X,Y);
    if(Target>=0 && (ForwardIntent(DzWorld::Intent::Remove,Target) || Inventory->Unequip(Target))) {RefreshPreview();return;}
    const int32 Recipe=HUD->RecipeAt(X,Y);
    if(Recipe>=0) {if(!ForwardIntent(DzWorld::Intent::Learn,Recipe,1)) Inventory->LearnRecipe(Recipe);return;}
    const int32 Cell=HUD->InventorySlotAt(X,Y);
    if(Cell>=0) {MarkedSlot=-1;SelectSlot(Cell);UseSelected();}
}
/** Avoids turning the world camera while selecting items. */
void ASurvivalCharacter::LookYaw(float Value) { if(!bInventoryOpen) AddControllerYawInput(Value); }
/** Avoids tilting the world camera while selecting items. */
void ASurvivalCharacter::LookPitch(float Value) { if(!bInventoryOpen) AddControllerPitchInput(Value); }
/** Avoids jumping while the backpack is open. */
void ASurvivalCharacter::TryJump() { if(!bInventoryOpen && !bCrouchHeld && !bIsCrouched) Jump(); }

/** Splits a selected stack while the backpack is open. */
void ASurvivalCharacter::SplitSelected() { if(StyleRow<0 && bInventoryOpen && Inventory && !ForwardIntent(DzWorld::Intent::Split,SelectedSlot)) Inventory->SplitItem(SelectedSlot); }


/** Toggles construction without interfering with inventory selection. */
void ASurvivalCharacter::ToggleBuild() {if(!bInventoryOpen) bBuildMode=!bBuildMode;}
/** Moves to the next original recipe. */
void ASurvivalCharacter::NextBuild() {if(bBuildMode) BuildPiece=SurvivalBuild::Next(BuildPiece);}
/** Rotates 90 degrees about the vertical axis. */
void ASurvivalCharacter::RotateBuild() {if(bBuildMode) BuildQuarter=(BuildQuarter+1)%4;}
/** Shows exact material cost and explicit controls. */
FString ASurvivalCharacter::GetBuildHint() const
{
    const auto Def=SurvivalBuild::Definition(BuildPiece);
    const auto Second=SurvivalBuild::Extra(BuildPiece);
    const FString More=Second.Amount?FString::Printf(TEXT(" + %d %s"),Second.Amount,*USurvivalInventoryComponent::ItemName(static_cast<ESurvivalItem>(Second.Material))):FString();
    return FString::Printf(TEXT("BUILD: %s (%d %s%s) | C next | R rotate | LMB place | X demolish | B exit"),
        *ASurvivalBuildActor::PieceName(BuildPiece),Def.Amount,*USurvivalInventoryComponent::ItemName(static_cast<ESurvivalItem>(Def.Material)),*More);
}

/** Finds a snapped, walkable surface and verifies the whole intended footprint. */
bool ASurvivalCharacter::FindBuildSite(FVector& Center,FVector& Extent,FQuat& Rotation) const
{
    Center=FVector::ZeroVector; Extent=FVector::ZeroVector; Rotation=FQuat::Identity;
    if(!GetWorld() || !FollowCamera) return false;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(BuildSite),false,this);
    FHitResult Hit;
    const FVector Origin=FollowCamera->GetComponentLocation();
    const FVector End=Origin+FollowCamera->GetForwardVector()*(FVector::Dist(Origin,GetActorLocation())+500.);
    if(!GetWorld()->LineTraceSingleByChannel(Hit,Origin,End,ECC_Visibility,Params) || Hit.ImpactNormal.Z<.7 ||
        Cast<ASurvivalBuildActor>(Hit.GetActor()) || Cast<ASurvivalHarvestActor>(Hit.GetActor())) return false;
    const FVector Snapped(SurvivalBuild::Snap(Hit.ImpactPoint.X),SurvivalBuild::Snap(Hit.ImpactPoint.Y),Hit.ImpactPoint.Z);
    FHitResult Ground;
    if(!GetWorld()->LineTraceSingleByChannel(Ground,Snapped+FVector(0,0,100),Snapped-FVector(0,0,200),ECC_Visibility,Params) ||
       Ground.ImpactNormal.Z<.7 || Cast<ASurvivalBuildActor>(Ground.GetActor()) || Cast<ASurvivalHarvestActor>(Ground.GetActor())) return false;
    const auto Def=SurvivalBuild::Definition(BuildPiece);
    Extent=FVector(Def.Width,Def.Depth,Def.Height)*.5;
    Center=Ground.ImpactPoint+FVector(0,0,Extent.Z+1.+(BuildPiece==SurvivalBuild::Piece::Roof?222.:0.));
    Rotation=FRotator(0.,90.*BuildQuarter,0.).Quaternion();
    if(FVector::DistSquared2D(Center,GetActorLocation())>FMath::Square(500.) ||
       FVector::DistSquared2D(Center,GetActorLocation())<FMath::Square(145.)) return false;
    // The overlap box sits just above the ground and is slightly contracted to permit neighboring pieces.
    const FCollisionShape Shape=FCollisionShape::MakeBox(Extent-FVector(2,2,2));
    FCollisionQueryParams OverlapParams(SCENE_QUERY_STAT(BuildOverlap),false);
    // Harvest nodes use query-only visibility collision, so reserve their ground footprint explicitly.
    for(TActorIterator<ASurvivalHarvestActor> It(GetWorld()); It; ++It)
        if(FVector::DistSquared2D(Center,It->GetActorLocation())<FMath::Square(130.)) return false;
    for(TActorIterator<ASurvivalMentorActor> It(GetWorld()); It; ++It)
        if(FVector::DistSquared2D(Center,It->GetActorLocation())<FMath::Square(145.)) return false;
    // Reject unsupported corners on sloped terrain, including voids beneath the piece.
    for(int32 X : {-1,1}) for(int32 Y : {-1,1}) {
        const FVector Corner=Ground.ImpactPoint+Rotation.RotateVector(FVector(X*(Extent.X-4.),Y*(Extent.Y-4.),0));
        FHitResult Support;
        if(!GetWorld()->LineTraceSingleByChannel(Support,Corner+FVector(0,0,20),Corner-FVector(0,0,20),ECC_Visibility,Params) ||
            Support.ImpactNormal.Z<.7 || Cast<ASurvivalBuildActor>(Support.GetActor()) || Cast<ASurvivalHarvestActor>(Support.GetActor())) return false;
    }
    return !GetWorld()->OverlapBlockingTestByChannel(Center,Rotation,ECC_Pawn,Shape,OverlapParams);
}

/** Reuses the exact placement validation for a green/red outline. */
void ASurvivalCharacter::DrawBuildPreview() const
{
    FVector Center,Extent; FQuat Rotation;
    const bool Valid=FindBuildSite(Center,Extent,Rotation);
    if(!Extent.IsNearlyZero()) DrawDebugBox(GetWorld(),Center,Extent,Rotation,Valid && Inventory && Inventory->CanBuild(BuildPiece)?FColor::Green:FColor::Red,false,0.,0,2.);
}

/** Applies collision validation and cost before marking a construction refundable. */
void ASurvivalCharacter::PlaceBuild()
{
    if(ForwardIntent(DzWorld::Intent::Build,static_cast<int32>(BuildPiece),BuildQuarter)) return;
    if(!HasAuthority() || !Inventory || !Vitals || Vitals->GetVitals().Health<=0.f) return;
    FVector Center,Extent; FQuat Rotation;
    if(!FindBuildSite(Center,Extent,Rotation)) {Inventory->SetNotice(TEXT("Invalid construction site"));return;}
    if(!Inventory->GetStory().AllowsBuild()) {Inventory->SetNotice(TEXT("Learn construction through the story; J journal"));return;}
    if(!Inventory->CanBuild(BuildPiece)) {Inventory->SetNotice(TEXT("Not enough materials"));return;}
    FActorSpawnParameters Params; Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Built=GetWorld()->SpawnActor<ASurvivalBuildActor>(ASurvivalBuildActor::StaticClass(),Center,Rotation.Rotator(),Params);
    if(!IsValid(Built)) return;
    Built->SetPiece(BuildPiece);
    const auto Before=Inventory->GetStory().GetStage();
    if(!Inventory->SpendBuild(BuildPiece)) {Built->Destroy();return;}
    Built->MarkPaid();
    if(Inventory->GetStory().GetStage()==Before) Inventory->SetNotice(TEXT("Construction placed"));
}

/** Only player-paid pieces are eligible; reject full inventory before destroying. */
void ASurvivalCharacter::DemolishBuild()
{
    if(ForwardIntent(DzWorld::Intent::Demolish)) return;
    if(!bBuildMode || bInventoryOpen || !HasAuthority() || !Inventory || !Vitals || Vitals->GetVitals().Health<=0.f) return;
    auto* Built=Cast<ASurvivalBuildActor>(FindInteractionTarget());
    if(!IsValid(Built) || !Built->IsPlayerBuilt()) return;
    // Actor destruction in the game thread prevents a second interaction with this piece.
    if(!Inventory->RefundBuild(Built->GetPiece())) {Inventory->SetNotice(TEXT("Backpack full - construction remains"));return;}
    Built->MarkRefunded();
    Built->SetActorEnableCollision(false);
    Built->Destroy();
    Inventory->SetNotice(TEXT("Construction demolished; half materials returned"));
}


/** Native capsule crouch requests collision-safe height change and stops sprint. */
void ASurvivalCharacter::StartCrouch()
{
    if(bInventoryOpen) return;
    bCrouchHeld=true; bSprintHeld=false;
    Crouch();
}

/** Native UnCrouch waits for sufficient overhead space. */
void ASurvivalCharacter::StopCrouch()
{
    bCrouchHeld=false; UnCrouch();
}

/** Opens only a local, collision-free preview, far away from normal scene geometry. */
void ASurvivalCharacter::RefreshPreview()
{
    if(!bInventoryOpen || !IsLocallyControlled() || !GetWorld() || !Inventory) return;
    if(!IsValid(Preview)) {
        FActorSpawnParameters Params; Params.Owner=this;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        Preview=GetWorld()->SpawnActor<ASurvivalPreviewActor>(ASurvivalPreviewActor::StaticClass(),
            GetActorLocation()+FVector(0,0,50000),FRotator::ZeroRotator,Params);
    }
    if(IsValid(Preview)) Preview->UpdatePreview(*this,*Inventory);
}

/** Destroy the capture on close; no preview actor persists in the level. */
void ASurvivalCharacter::ClosePreview()
{
    if(IsValid(Preview)) Preview->Destroy();
    Preview=nullptr;
}

/** Rotates the model while the inventory is active. */
void ASurvivalCharacter::RotatePreview()
{
    if(bInventoryOpen && IsValid(Preview)) Preview->RotatePreview();
}

/** Accesses the preview texture without exposing capture internals. */
UTextureRenderTarget2D* ASurvivalCharacter::GetPreviewTexture() const
{
    return IsValid(Preview)?Preview->GetTexture():nullptr;
}

/** Ensures no orphan preview actor after pawn destruction or map exit. */
void ASurvivalCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if(bStylePaused) UGameplayStatics::SetGamePaused(this,false);
    ClosePreview(); Super::EndPlay(EndPlayReason);
}

/** Mirror live equipment state without duplicating inventory stacks. */
int32 ASurvivalCharacter::ActiveGearSlot() const
{
    if(Inventory && ActiveWeaponSlot>=0 && Inventory->GetWorn(ActiveWeaponSlot)!=ESurvivalItem::None)
        return ActiveWeaponSlot;
    const auto Tool=ActiveHarvestTool();
    if(Tool==SurvivalHarvest::Tool::Axe) return static_cast<int32>(SurvivalEquipment::Slot::Axe);
    if(Tool==SurvivalHarvest::Tool::Pickaxe) return static_cast<int32>(SurvivalEquipment::Slot::Pickaxe);
    return -1;
}

/** Utility remains independent of weapon shortcuts and the eight-slot bar. */
void ASurvivalCharacter::EquipHammer()
{
    if(!Inventory || bInventoryOpen) return;
    if(Inventory->GetWorn(static_cast<int>(SurvivalEquipment::Slot::Utility))==ESurvivalItem::None) {
        Inventory->SetNotice(TEXT("Equip a tool in Utility first"));
        return;
    }
    ActiveWeaponSlot=-1;
    EquippedTool=SurvivalHarvest::Tool::Hammer;
}

/** Rotate both imported and fallback meshes around a virtual grip in camera space. */
void ASurvivalCharacter::AnimateTools(float Seconds)
{
    using namespace SurvivalHarvest;
    if(!GetWorld() || !ToolRoot) return;
    const auto ToolNow=ActiveHarvestTool();
    if(bInventoryOpen || bBuildMode || !Vitals || Vitals->GetVitals().Health<=0.f || StrokeState.Current!=ToolNow) {
        StrokeState.Cancel();
        StrokeTarget.Reset();
    }
    const double Now=GetWorld()->GetTimeSeconds();
    const bool ContactFrame=StrokeState.Contact(Now);
    const double Age=ContactFrame?ContactTime(ToolNow):Now-StrokeState.Start;
    const auto Pose=Stroke(StrokeState.Current,Age);
    if(ContactFrame) ResolveContact();
    if(Age>=SwingSeconds) StrokeState.Cancel();
    const double Speed=GetCharacterMovement()->IsMovingOnGround()?GetVelocity().Size2D():0.;
    StepAngle=FMath::Fmod(StepAngle+Seconds*Speed*.033,6.283185307);
    BobStrength=FMath::FInterpTo(BobStrength,FMath::Clamp(Speed/420.,0.,1.35),double(Seconds),10.);
    const auto Gait=Bob(StepAngle,BobStrength);
    const FQuat Rotation=FRotator(Pose.Pitch,Pose.Yaw+Gait.Yaw,Pose.Roll+Gait.Roll).Quaternion();
    const FVector Grip=ToolNow==Tool::Hammer?FVector(72,39,-39):FVector(79,51,-51);
    const FVector Offset(Pose.Forward,Pose.Side+Gait.Side,Pose.Up+Gait.Up);
    ToolRoot->SetRelativeLocationAndRotation(Grip-Rotation.RotateVector(Grip)+Offset,Rotation);
}

/** Never redirect a swing to another resource, even if the player changes aim mid-stroke. */
void ASurvivalCharacter::ResolveContact()
{
    if(!HasAuthority() || !Inventory || !StrokeTarget.IsValid()) return;
    FHitResult Hit;
    auto* Node=Cast<ASurvivalHarvestActor>(FindInteractionTarget(&Hit));
    if(!Node || Node!=StrokeTarget.Get()) return;
    bool Connected=false;
    Inventory->SetNotice(Node->Strike(StrokeState.Current,Connected));
    if(Connected) EmitChips(Hit,Node->bRock);
}

/** Reuse a single eight-fragment burst. Never create collision or inventory objects. */
void ASurvivalCharacter::EmitChips(const FHitResult& Hit,bool bStone)
{
    if(!IsLocallyControlled() || !GetWorld()) return;
    if(Chips.IsEmpty()) {
        auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        if(!Cube) return;
        for(int32 I=0;I<8;++I) {
            auto* Chip=NewObject<UStaticMeshComponent>(this);
            Chip->SetStaticMesh(Cube);
            Chip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Chip->SetCanEverAffectNavigation(false);
            Chip->SetCastShadow(false);
            Chip->SetVisibility(false);
            Chip->RegisterComponent();
            Chips.Add(Chip);
        }
    }
    ChipOrigin=Hit.ImpactPoint+Hit.ImpactNormal*3.;
    ChipNormal=Hit.ImpactNormal;
    ChipStart=GetWorld()->GetTimeSeconds();
    for(auto& Chip:Chips) {
        SurvivalArt::Apply(*Chip,bStone?TEXT("Stone"):TEXT("Timber"));
        Chip->SetWorldScale3D(bStone?FVector(.036,.024,.027):FVector(.065,.017,.013));
        Chip->SetWorldLocation(ChipOrigin);
        Chip->SetVisibility(true);
    }
}

/** Ballistic motion in world coordinates, independent of player and camera movement. */
void ASurvivalCharacter::AnimateChips()
{
    if(ChipStart<0. || !GetWorld()) return;
    const double T=GetWorld()->GetTimeSeconds()-ChipStart;
    if(T>=.39) {
        for(auto& Chip:Chips) Chip->SetVisibility(false);
        ChipStart=-1.;
        return;
    }
    for(int32 I=0;I<Chips.Num();++I) {
        const double A=2.4*I;
        const FVector Velocity=ChipNormal*(95.+I*8.)+FVector(74.*FMath::Cos(A),74.*FMath::Sin(A),95.+(I%4)*34.);
        const FVector Position=ChipOrigin+Velocity*T+FVector(0,0,-490.*T*T);
        Chips[I]->SetWorldLocationAndRotation(Position,FRotator(T*630.,I*47.+T*475.,T*810.));
    }
}

/** The hand shares the tool root. Track only the flexible forearm from a fixed elbow. */
void ASurvivalCharacter::TrackWrist()
{
    if(!GripHand->IsVisible() || !GripSleeve->GetStaticMesh()) return;
    const FVector Joint=GripHand->GetRelativeLocation()+GripHand->GetRelativeRotation().RotateVector(FVector(-8,4,-3));
    const FVector Wrist=ToolRoot->GetRelativeTransform().TransformPosition(Joint);
    const FVector Delta=FVector(20,53,-65)-Wrist;
    const auto Bounds=GripSleeve->GetStaticMesh()->GetBounds();
    const double Unit=20.5/FMath::Max(double(Bounds.BoxExtent.Z),.001);
    const FVector Axis=Bounds.Origin.Z<0.?-FVector::UpVector:FVector::UpVector;
    const FQuat Aim=FQuat::FindBetweenNormals(Axis,Delta.GetSafeNormal());
    GripSleeve->SetRelativeTransform(FTransform(Aim,Wrist,FVector(Unit,Unit,Unit*Delta.Size()/40.)));
}

/** Validate the original target every frame. Releasing stops repeats but lets a committed blow finish. */
void ASurvivalCharacter::ContinueGathering()
{
    auto* Node=Cast<ASurvivalHarvestActor>(HeldNode.Get());
    if(!Node) return;
    const auto* PC=Cast<APlayerController>(Controller);
    if(!PC || !PC->IsInputKeyDown(EKeys::LeftMouseButton) || bInventoryOpen || bBuildMode ||
       !Vitals || Vitals->GetVitals().Health<=0.f || !Node->CanContinue(ActiveHarvestTool()) ||
       FindInteractionTarget()!=Node) {
        HeldNode.Reset();
        return;
    }
    if(StrokeState.Current==SurvivalHarvest::Tool::Hands) SwingTool();
}

/** Keep the appearance outside the files replaced by project updates. */
void ASurvivalCharacter::StyleConfig(bool Save)
{
    if(!GConfig) return;
    for(int32 I=0;I<SurvivalAvatar::Count;++I) {
        const FString Key=FString::Printf(TEXT("Option%d"),I);
        int32 Number=Appearance.Value[I];
        if(Save) GConfig->SetInt(TEXT("SurvivalAppearance"),*Key,Number,GGameUserSettingsIni);
        else if(GConfig->GetInt(TEXT("SurvivalAppearance"),*Key,Number,GGameUserSettingsIni)) Appearance.Set(I,Number);
    }
    if(Save) GConfig->Flush(false,GGameUserSettingsIni);
}

/** P opens from play or the backpack. Tab discards the working copy. */
void ASurvivalCharacter::ToggleStyle()
{
    if(bStartingStyle) return;
    if(!Inventory || !Vitals || Vitals->GetVitals().Health<=0.f) return;
    if(StyleRow<0) {
        if(!bInventoryOpen) ToggleInventory();
        PreviousStyle=Appearance;StyleRow=0;
    } else {
        StyleConfig(true);StyleRow=-1;bPortrait=false;
        Inventory->SetNotice(TEXT("Character appearance saved"));
    }
    RefreshPreview();
}

/** Toggle face framing only while the creator owns the preview. */
void ASurvivalCharacter::TogglePortrait()
{
    if(StyleRow>=0) {bPortrait=!bPortrait;RefreshPreview();}
}

/** Arrow navigation and mouse actions share the same bounded selector. */
void ASurvivalCharacter::EditStyle(int32 RowDelta,int32 ValueDelta)
{
    const int32 Rows=SurvivalAvatar::Count;
    StyleRow=(StyleRow+Rows+RowDelta)%Rows;
    if(ValueDelta) {Appearance.Set(StyleRow,Appearance.Value[StyleRow]+ValueDelta);RefreshPreview();}
}


/** F10 enables an explicitly local, standalone third-person art test. */
void ASurvivalCharacter::ToggleHumanoid()
{
    if(!IsLocallyControlled() || GetNetMode()!=NM_Standalone || bInventoryOpen || !Inventory ||
       !Vitals || Vitals->GetVitals().Health<=0.f) return;
    if(bHumanoidMode) {
        CastChecked<USurvivalGaitComponent>(HumanoidVisual.Get())->SetStride(0.,0.);
        bHumanoidMode=bHumanoidVisible=false;HumanoidVisual->SetVisibility(false);
        HumanoidVisual->SetComponentTickEnabled(false);HumanoidTool->SetVisibility(false);
        HumanoidDemoStart=-1.;LastHumanoidItem=-1;
        Inventory->SetNotice(TEXT("Humanoid test disabled"));
        return;
    }
    FString Reason;
    if(!SurvivalHumanoid::Load(*HumanoidVisual,HumanoidClips,Appearance,
                             GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(),Reason)) {
        Inventory->SetNotice(Reason);return;
    }
    HumanoidStyle=Appearance;HumanoidCurrent=SurvivalHumanoid::Clip::Count;
    bHumanoidMode=true;LastHumanoidItem=-1;HumanoidVisual->SetComponentTickEnabled(true);
    Inventory->SetNotice(TEXT("Experimental humanoid | arrows: cosmetic motions | F10 off"));
}

/** Directional actions here are animation tests, never a new combat mechanic. */
void ASurvivalCharacter::PreviewHumanoidAction(SurvivalHumanoid::Direction Direction)
{
    if(!bHumanoidMode || !Inventory || bInventoryOpen || bBuildMode || !Vitals ||
       Vitals->GetVitals().Health<=0.f || StrokeState.Current!=SurvivalHarvest::Tool::Hands) return;
    const auto Item=Inventory->GetActiveVisualItem(ActiveWeaponSlot,EquippedTool);
    auto Clip=SurvivalHumanoid::Action(static_cast<SurvivalInventory::Item>(Item),Direction);
    if(Clip==SurvivalHumanoid::Clip::Idle &&
       Inventory->GetWorn(static_cast<int32>(SurvivalEquipment::Slot::Shield))==ESurvivalItem::WoodenShield)
        Clip=SurvivalHumanoid::Clip::ShieldBlock;
    if(Clip==SurvivalHumanoid::Clip::Idle)return;
    StartHumanoidDemo(Clip);
    Inventory->SetNotice(TEXT("Animation preview only; no combat damage"));
}

/** Avoid restarting a finite visual action on every repeated press. */
void ASurvivalCharacter::StartHumanoidDemo(SurvivalHumanoid::Clip Clip)
{
    if(!bHumanoidMode || !GetWorld() || Clip==SurvivalHumanoid::Clip::Idle)return;
    const double Now=GetWorld()->GetTimeSeconds();
    if(HumanoidDemoStart>=0. && Now-HumanoidDemoStart<SurvivalHumanoid::Info(HumanoidDemo).Frames/30.)return;
    HumanoidDemo=Clip;HumanoidDemoStart=Now;HumanoidCurrent=SurvivalHumanoid::Clip::Count;
}

/** Compose cosmetic locomotion and action playback with original harvest timing. */
void ASurvivalCharacter::UpdateHumanoid()
{
    using namespace SurvivalHumanoid;
    if(!bHumanoidMode || !GetWorld() || !Inventory || !Vitals || !FollowCamera)return;
    const bool Visible=!bInventoryOpen && !bBuildMode && Vitals->GetVitals().Health>0.f &&
        FVector::Dist(FollowCamera->GetComponentLocation(),GetActorLocation())>180.;
    if(Visible!=bHumanoidVisible) {
        HumanoidVisual->SetVisibility(Visible);HumanoidTool->SetVisibility(false);
        bHumanoidVisible=Visible;LastHumanoidItem=-1;
    }
    if(!Visible) {
        CastChecked<USurvivalGaitComponent>(HumanoidVisual.Get())->SetStride(0.,0.);
        return;
    }
    if(FMemory::Memcmp(HumanoidStyle.Value,Appearance.Value,sizeof(Appearance.Value))!=0) {
        if(HumanoidStyle.Value[SurvivalAvatar::Body]!=Appearance.Value[SurvivalAvatar::Body]) {
            FString Reason;
            if(!Load(*HumanoidVisual,HumanoidClips,Appearance,GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(),Reason)) {
                bHumanoidMode=bHumanoidVisible=false;HumanoidVisual->SetVisibility(false);
                HumanoidVisual->SetComponentTickEnabled(false);HumanoidTool->SetVisibility(false);
                Inventory->SetNotice(Reason);return;
            }
            LastHumanoidItem=-1;HumanoidCurrent=Clip::Count;
        }
        ApplyProfile(*HumanoidVisual,Appearance,GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight());
        HumanoidStyle=Appearance;
    }
    HumanoidVisual->SetRelativeLocation(FVector(0,0,-GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
    const bool Consuming=HumanoidDemoStart>=0. && (HumanoidDemo==Clip::Eat || HumanoidDemo==Clip::Drink) &&
        GetWorld()->GetTimeSeconds()-HumanoidDemoStart<Info(HumanoidDemo).Frames/30. &&
        StrokeState.Current==SurvivalHarvest::Tool::Hands;
    const auto Item=Consuming?ESurvivalItem::None:Inventory->GetActiveVisualItem(ActiveWeaponSlot,EquippedTool);
    const int32 ID=static_cast<int32>(Item);
    if(LastHumanoidItem!=ID) {
        LastHumanoidItem=ID;AttachTool(*HumanoidTool,*HumanoidVisual,static_cast<SurvivalInventory::Item>(Item));
    }
    const double Now=GetWorld()->GetTimeSeconds(),Speed=GetVelocity().Size2D();
    const bool Sprint=SurvivalMovement::CanSprint(bSprintHeld,bCrouchHeld,bIsCrouched,bInventoryOpen,
                                                Vitals->CanSprint(),Speed>5.);
    Clip Next=Locomotion(Speed,Sprint,bIsCrouched,GetCharacterMovement()->IsFalling());
    double Position=-1.;
    if(StrokeState.Current!=SurvivalHarvest::Tool::Hands && StrokeState.Current==ActiveHarvestTool()) {
        Next=Harvest(StrokeState.Current);
        Position=HarvestPosition(StrokeState.Current,HarvestSample(StrokeState,Now));
    } else if(HumanoidDemoStart>=0.) {
        const double Age=Now-HumanoidDemoStart;
        if(Age<Info(HumanoidDemo).Frames/30.) {Next=HumanoidDemo;Position=FMath::Max(0.,Age);}
        else HumanoidDemoStart=-1.;
    }
    // Idle supplies a reference pose. Preserve equipped grips during locomotion.
    auto& Gait = *CastChecked<USurvivalGaitComponent>(HumanoidVisual.Get());
    const bool FreeHands = Item == ESurvivalItem::None;
    switch (Next) {
        case Clip::Walk: Gait.SetStride(19., 9., .05, FreeHands ? .33 : 0.); Next=Clip::Idle; break;
        case Clip::Run: Gait.SetStride(26., 15., .14, FreeHands ? .81 : 0.); Next=Clip::Idle; break;
        case Clip::Sprint: Gait.SetStride(31., 21., .21, FreeHands ? 1.05 : 0.); Next=Clip::Idle; break;
        case Clip::CrouchWalk: Gait.SetStride(14., 5., .33, FreeHands ? .48 : 0.); Next=Clip::CrouchIdle; break;
        default: Gait.SetStride(0., 0.); break;
    }
    if(Next!=HumanoidCurrent) {
        const auto* Found=HumanoidClips.Find(FName(UTF8_TO_TCHAR(Info(Next).Name)));
        if(!Found || !Found->Get())return;
        HumanoidVisual->PlayAnimation(Found->Get(),Info(Next).Loop);HumanoidCurrent=Next;
    }
    HumanoidVisual->SetPlayRate(Position>=0.?0.f:1.f);
    if(Position>=0.)HumanoidVisual->SetPosition(static_cast<float>(Position),false);
}

