#include "SurvivalCharacter.h"
#include "SurvivalNocking.h"
#include "Components/BoxComponent.h"
#include "SurvivalBrood.h"
#include "SurvivalForgeView.h"
#include "SurvivalTreeChoice.h"
#include "SurvivalFieldUI.h"
#include "SurvivalValleyModel.h"
#include "SurvivalPanel.h"
#include "SurvivalStationModel.h"
#include "Kismet/KismetSystemLibrary.h"
#include "ProceduralMeshComponent.h"
#include "SurvivalMineLift.h"
#include "SurvivalMineExploration.h"
#include "SurvivalMineLadder.h"
#include "SurvivalMineMotionModel.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Components/CapsuleComponent.h"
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
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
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
    ClimbVisual=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("R11ClimbVisual"));
    ClimbVisual->SetupAttachment(GetRootComponent());
    ClimbVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ClimbVisual->SetGenerateOverlapEvents(false);ClimbVisual->SetCanEverAffectNavigation(false);
    ClimbVisual->SetVisibility(false);ClimbVisual->SetComponentTickEnabled(false);
    Vitals = CreateDefaultSubobject<USurvivalVitalsComponent>(TEXT("Vitals"));
    Inventory = CreateDefaultSubobject<USurvivalInventoryComponent>(TEXT("Inventory"));
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(GetRootComponent());
    TargetCameraDistance = SurvivalCameraZoom::DefaultDistance;
    CameraBoom->TargetArmLength = 0.f;
    CameraBoom->TargetOffset.Z = BaseEyeHeight;
    CameraBoom->bUsePawnControlRotation = true;
    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom);
    FollowCamera->bUsePawnControlRotation = false;
    ToolRoot=CreateDefaultSubobject<USceneComponent>(TEXT("ToolMotion"));
    ToolRoot->SetupAttachment(FollowCamera);
    OffhandShield=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OffhandShield"));
    OffhandShield->SetupAttachment(FollowCamera.Get());
    OffhandShield->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    OffhandShield->SetGenerateOverlapEvents(false);
    OffhandShield->SetCastShadow(false);
    OffhandShield->SetVisibility(false);
    RegionalShield=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("BiomeShield"));
    RegionalShield->SetupAttachment(FollowCamera.Get());
    RegionalShield->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RegionalShield->SetGenerateOverlapEvents(false);
    RegionalShield->SetCastShadow(false);
    RegionalShield->SetVisibility(false);
    RegionalShield->SetRelativeRotation(FRotator(-9,24,0));
    ForgeHeld=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("RegionalWeapon"));
    ForgeHeld->SetupAttachment(ToolRoot);
    ForgeHeld->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ForgeHeld->SetVisibility(false);
    ForgeHeld->SetCastShadow(false);
    LeftFist=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftFist"));
    LeftSleeve=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftForearm"));
    GripHand=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightGrip"));
    GripSleeve=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Forearm"));
    HeldVisual=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeldEquipmentVisual"));
    HeldFallback=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeldEquipmentFallback"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Missile=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DuelMissile"));
    Missile->SetupAttachment(GetRootComponent());
    BackQuiver=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LesnikBack"));
    BackQuiver->SetupAttachment(GetRootComponent());
    NockedArrow=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LesnikArrow"));
    NockedArrow->SetupAttachment(ToolRoot.Get());
    StringTop=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BowStringTop"));
    StringBottom=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BowStringBottom"));
    StringTop->SetupAttachment(ToolRoot.Get());
    StringBottom->SetupAttachment(ToolRoot.Get());
    for(auto* Part:{BackQuiver.Get(),NockedArrow.Get(),StringTop.Get(),StringBottom.Get()}){
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetVisibility(false);
    }
    BowCase=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("RegionalQuiver"));
    BowCase->SetupAttachment(GetRootComponent());
    DrawArrow=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("RegionalNock"));
    DrawArrow->SetupAttachment(ToolRoot.Get());
    FlyingArrow=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("RegionalFlight"));
    FlyingArrow->SetupAttachment(Missile.Get());
    FlyingArrow->SetRelativeLocation(FVector(-80,0,0));
    for(auto* Part:{BowCase.Get(),DrawArrow.Get(),FlyingArrow.Get()}){
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetVisibility(false);
    }
    Missile->SetAbsolute(true,true,true);
    Missile->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Missile->SetVisibility(false);
    if(Cube.Succeeded()) Missile->SetStaticMesh(Cube.Object);
    if(Cube.Succeeded()) {HeldVisual->SetStaticMesh(Cube.Object);HeldFallback->SetStaticMesh(Cube.Object);}
    for(UStaticMeshComponent* Visual:{HeldVisual.Get(),HeldFallback.Get(),GripHand.Get(),GripSleeve.Get(),LeftFist.Get(),LeftSleeve.Get()}) {
        Visual->SetupAttachment((Visual==GripSleeve.Get() || Visual==LeftSleeve.Get())?static_cast<USceneComponent*>(FollowCamera.Get()):ToolRoot.Get());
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
    if(GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("DZGroundMovie")))return;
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
        for(TActorIterator<ASurvivalSceneryActor> It(GetWorld());It;++It) if(It->Expanded){ Valley=*It;break; }
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("Dom50")) && !DzMineExplore::IsTestWorld(GetWorld())) CreateHouse();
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
    bStylePaused=!FParse::Param(FCommandLine::Get(),TEXT("DZValleyBattle")) && !FParse::Param(FCommandLine::Get(),TEXT("DZCheck")) && !UGameplayStatics::IsGamePaused(this) && UGameplayStatics::SetGamePaused(this,true);
}

/** Save before restoring movement and the game input mode. */
void ASurvivalCharacter::EnterWorld()
{
    if(MenuVisible){ MenuAction(MenuSelection);return; }
    if(bBuildMode){
        if(BuildPointer()) ChoosePlan(FocusRecipe);
        else BuildClick();
        return;
    }
    if(!bStartingStyle || !CommitRace()) return;
    if(!FParse::Param(FCommandLine::Get(),TEXT("DZCheck")) && !FParse::Param(FCommandLine::Get(),TEXT("DZValleyBattle"))) StyleConfig(true);
    StyleRow=-1;
    bPortrait=false;
    bStartingStyle=false;
    ToggleInventory();
    if(bStylePaused) UGameplayStatics::SetGamePaused(this,false);
    bStylePaused=false;
    if(Valley.IsValid() && FParse::Param(FCommandLine::Get(),TEXT("DuelArena"))) PrepareArena();
}

/** Registers movement, mouse, sprint, and interaction bindings. */
void ASurvivalCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    PlayerInputComponent->BindKey(EKeys::PageUp,IE_Pressed,this,&ASurvivalCharacter::InspectHeroNode);
    PlayerInputComponent->BindKey(EKeys::PageDown,IE_Pressed,this,&ASurvivalCharacter::ToggleAttributes);
    PlayerInputComponent->BindKey(EKeys::Insert,IE_Pressed,this,&ASurvivalCharacter::ToggleHeroSheet);
    PlayerInputComponent->BindKey(EKeys::LeftBracket,IE_Pressed,this,&ASurvivalCharacter::PreviousDiscipline);
    PlayerInputComponent->BindKey(EKeys::RightBracket,IE_Pressed,this,&ASurvivalCharacter::NextDiscipline);
    PlayerInputComponent->BindKey(EKeys::End,IE_Pressed,this,&ASurvivalCharacter::TrainHero);
    PlayerInputComponent->BindKey(EKeys::Escape,IE_Pressed,this,&ASurvivalCharacter::EscapeMenu).bExecuteWhenPaused=true;
    PlayerInputComponent->BindKey(EKeys::F5,IE_Pressed,this,&ASurvivalCharacter::SaveOutsideLadder);
    PlayerInputComponent->BindKey(EKeys::F6,IE_Pressed,this,&ASurvivalCharacter::LoadOutsideMine).bExecuteWhenPaused=true;
    PlayerInputComponent->BindKey(EKeys::Home,IE_Pressed,this,&ASurvivalCharacter::ImportOutsideMine).bExecuteWhenPaused=true;
    PlayerInputComponent->BindKey(EKeys::F2,IE_Pressed,this,&ASurvivalCharacter::ToggleTown);
    PlayerInputComponent->BindKey(EKeys::F3,IE_Pressed,this,&ASurvivalCharacter::NextTown);
    PlayerInputComponent->BindKey(EKeys::F4,IE_Pressed,this,&ASurvivalCharacter::NextGoods);
    PlayerInputComponent->BindKey(EKeys::F7,IE_Pressed,this,&ASurvivalCharacter::UseTown);
    PlayerInputComponent->BindKey(EKeys::Enter,IE_Pressed,this,&ASurvivalCharacter::EnterWorld).bExecuteWhenPaused=true;
    PlayerInputComponent->BindKey(EKeys::T,IE_Pressed,this,&ASurvivalCharacter::ActivateRacePower);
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
    PlayerInputComponent->BindKey(EKeys::Y,IE_Pressed,this,&ASurvivalCharacter::NextMonster);
    PlayerInputComponent->BindKey(EKeys::L,IE_Pressed,this,&ASurvivalCharacter::StartDuel);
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
    PlayerInputComponent->BindKey(EKeys::LeftMouseButton,IE_Released,this,&ASurvivalCharacter::FieldRelease);
    PlayerInputComponent->BindAction(TEXT("InventoryClick"), IE_Pressed, this, &ASurvivalCharacter::InventoryClick).bExecuteWhenPaused=true;
    PlayerInputComponent->BindAction(TEXT("InventoryUnequipClick"), IE_Pressed, this, &ASurvivalCharacter::InventoryUnequipClick);
}

/** Applies sprint movement speed only if the energy system permits it. */
void ASurvivalCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(Valley.IsValid()){
        if(bStyleStarted && !bStartingStyle && GetNetMode()==NM_Standalone && Vitals && Vitals->GetVitals().Health>0.f){
            const auto Place=GetActorLocation()-Valley->ValleyOrigin;
            const int Pixel=Exploration.pixel(Place.Y)+256*Exploration.pixel(-Place.X);
            if(Pixel!=LastChartPixel){Exploration.explore(Place.X,Place.Y);LastChartPixel=Pixel;}
        }
        GoodsClock+=DeltaSeconds;
        while(GoodsClock>=1.f){LocalGoods.tick();GoodsClock-=1.f;}
    }
    if(GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("DZGroundMovie"))){GroundMovie();return;}
    if(GetNetMode()!=NM_Standalone) TickLanHero();
    SyncOwner(DeltaSeconds);
    if(IsLocallyControlled())FieldInput();
    if(HeroSheetOpen && IsLocallyControlled()){
        if(!SheetVisible())ToggleHeroSheet();
        else ReadTreePointer(false);
    }
    if(!bStyleStarted) StartCreator();
    if(GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("DZValleyBattle")))ValleyBattle(DeltaSeconds);
    static const bool Probe=FParse::Param(FCommandLine::Get(),TEXT("DZCheck"));
    if(Probe && GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("DZCreatorReview"))){ReviewCreator();return;}
    if(Probe && GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("DZBiomeTour"))){BiomeTour(DeltaSeconds);return;}
    if(Probe && GetNetMode()==NM_Standalone){
        if(FParse::Param(FCommandLine::Get(),TEXT("DZMotionQA"))) CheckMotion();
        else if(FParse::Param(FCommandLine::Get(),TEXT("DZHeroQA"))) CheckHeroProgress();
        else if(FParse::Param(FCommandLine::Get(),TEXT("DuelQA"))) DuelCheck();
        else if(FParse::Param(FCommandLine::Get(),TEXT("ValleyQA"))) ValleyCheck();
        else if(FParse::Param(FCommandLine::Get(),TEXT("CameraQA"))) CameraCheck();
        else if(FParse::Param(FCommandLine::Get(),TEXT("GuideQA"))) GuideCheck();
        else if(FParse::Param(FCommandLine::Get(),TEXT("MentorQA"))) MentorCheck();
        else if(FParse::Param(FCommandLine::Get(),TEXT("TreeQA"))) TreeCheck();
        else if(FParse::Param(FCommandLine::Get(),TEXT("HouseQA"))) HouseCheck();
        else if(FParse::Param(FCommandLine::Get(),TEXT("WearCheck"))) CheckWear();
        else if(FParse::Param(FCommandLine::Get(),TEXT("BuildCheck"))) CheckBuilding();
        else RideCheck();
    }
    if(bStartingStyle) return;
    UpdateHeldVisual();
    if(!Probe) TickWildlife(DeltaSeconds);
    TickDuel(DeltaSeconds);
    if(PlayerFall.active || DefeatView>0)return;
    if(bClimbing) {
        for(auto& Part:DemoParts) Part->SetVisibility(false);
        HideFigure();RidingDemo=false;SetForestView(false);if(RiderMesh) RiderMesh->SetVisibility(false);UpdateCameraZoom(DeltaSeconds);
        TickLadder(DeltaSeconds);
        UpdateClimbVisual();
        if(Vitals) Vitals->SetWantsSprint(false);
        AnimateChips();
        return;
    }
    AnimateTools(DeltaSeconds);
    PoseCombat(DeltaSeconds);
    TrackWrist();
    ContinueGathering();
    AnimateChips();
    if(bBuildMode && !bInventoryOpen) DrawBuildPreview();
    const bool bActiveSprint=SurvivalMovement::CanSprint(bSprintHeld,bCrouchHeld,bIsCrouched,bInventoryOpen,Vitals && Vitals->CanSprint(),GetVelocity().SizeSquared2D()>25.f);
    if (Vitals) Vitals->SetWantsSprint(bActiveSprint);
    const float Pace=Inventory?Inventory->HeroStats().Speed():1.f;
    const auto Traits=ActiveTraits();
    GetCharacterMovement()->MaxWalkSpeed = Pace*Traits.pace*(bActiveSprint ? SurvivalMovement::SprintSpeed*Traits.sprint : SurvivalMovement::WalkSpeed);
    GetCharacterMovement()->MaxWalkSpeedCrouched=SurvivalMovement::CrouchSpeed*Traits.sneak;
    if(HasAuthority() && Inventory && Vitals && Vitals->GetVitals().Health>0.f && !RidingDemo &&
       (GetNetMode()==NM_Standalone || LanBound) && GetCharacterMovement()->IsMovingOnGround() &&
       !GetCharacterMovement()->GetCurrentAcceleration().IsNearlyZero() && !FParse::Param(FCommandLine::Get(),TEXT("DuelArena"))){
        Inventory->Training.Travel(TravelCm,float(GetVelocity().Size2D())*DeltaSeconds,Inventory->GetStory());
    }
    const bool LocalDemo=GetNetMode()==NM_Standalone && IsLocallyControlled();
    if(LocalDemo) DemoTick(DeltaSeconds);
    UpdateCameraZoom(DeltaSeconds);
    if(LocalDemo) UpdateForestView();
}

/** Projects camera direction onto the ground for forward movement. */
void ASurvivalCharacter::MoveForward(float Value)
{
    if(bClimbing){LadderAxis=Value;return;}
    if (Evasion.remaining>0 || bInventoryOpen || BuildPointer() || !Controller || FMath::IsNearlyZero(Value)) return;
    const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Value);
}

/** Projects camera direction onto the ground for sideways movement. */
void ASurvivalCharacter::MoveRight(float Value)
{
    if(bClimbing)return;
    if (Evasion.remaining>0 || bInventoryOpen || BuildPointer() || !Controller || FMath::IsNearlyZero(Value)) return;
    const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Value);
}

/** Building, ladder and external demos retain their own framing. */
bool ASurvivalCharacter::EyeView() const
{
    return !bBuildMode && !bClimbing && !WalkDemo && !RidingDemo;
}

/** Maps wheel movement to the active camera. */
void ASurvivalCharacter::ZoomCamera(float Value)
{
    if(bInventoryOpen || SheetVisible()) return;
    if(bBuildMode && FMath::Abs(Value)>.01f){
        if(BuildPointer()) ShiftPlan(Value<0?1:-1);
        else if(!Removing) BuildQuarter=(BuildQuarter+(Value>0?1:3))%4;
        return;
    }
    if(EyeView()) TargetEyeFov=SurvivalCameraZoom::EyeZoom(TargetEyeFov,Value);
    else TargetCameraDistance=SurvivalCameraZoom::ApplyWheel(TargetCameraDistance,Value);
}

/** The arm still supplies controller rotation. Only an external view needs a lever arm. */
void ASurvivalCharacter::UpdateCameraZoom(float DeltaSeconds)
{
    if(!CameraBoom || !FollowCamera) return;
    const bool Lateral=WalkDemo && SideView && !bClimbing && !bBuildMode && !RidingDemo;
    CameraBoom->bUsePawnControlRotation=!Lateral;
    CameraBoom->SocketOffset=FVector::ZeroVector;
    if(Lateral){
        const auto Facing=FRotator(0,GetControlRotation().Yaw,0);
        if(MotionFrame>=15 && GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("DZMassQA"))){
            const double Progress=FMath::SmoothStep(30.,79.,double(MotionFrame));
            CameraBoom->SetWorldRotation(FRotator(-6.,Facing.Yaw+137.-47.*Progress,0));
            CameraBoom->TargetOffset=FVector(0,0,4);
            CameraBoom->TargetArmLength=436.f;
            CameraBoom->bDoCollisionTest=false;
            FollowCamera->SetFieldOfView(57.f);
            return;
        }
        if(MotionFrame>=15 && GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("DZHarnessQA"))){
            const double Orbit=FMath::SmoothStep(18.,106.,double((MotionFrame-15)%120));
            CameraBoom->SetWorldRotation(FRotator(-6.,Facing.Yaw+158.-182.*Orbit,0));
            CameraBoom->TargetOffset=FVector(0,0,4);
            CameraBoom->TargetArmLength=401.f;
            CameraBoom->bDoCollisionTest=false;
            FollowCamera->SetFieldOfView(57.f);
            return;
        }
        if(Training && DuelFrame>0 && GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("DZGripQA"))){
            int32 CarryView=-1;
            if(FParse::Value(FCommandLine::Get(),TEXT("DZCarryQA="),CarryView) && CarryView>=0 && CarryView<4){
                const bool ProfileShot=CarryView==0;
                const bool FightShot=ProfileShot && DuelFrame>238 && (!KillFrame || DuelFrame<KillFrame+20);
                const double CarryAngle=ProfileShot?90.:CarryView==1?136.:CarryView==2?38.:-137.;
                const FVector FrameCentre=ProfileShot?FVector(FightShot?75.:15.,0,4):
                    CarryView==1?FVector(11,-20,12):CarryView==2?FVector(-19,-15,33):FVector(18,0,23);
                CameraBoom->SetWorldRotation(FRotator(ProfileShot?-6.:-12.,Facing.Yaw+CarryAngle,0));
                CameraBoom->TargetOffset=Facing.RotateVector(FrameCentre);
                CameraBoom->TargetArmLength=ProfileShot?411.f:CarryView==1?168.f:CarryView==2?191.f:250.f;
                CameraBoom->bDoCollisionTest=false;
                FollowCamera->SetFieldOfView(ProfileShot?60.f:52.f);
                return;
            }
            const bool BowView=FParse::Param(FCommandLine::Get(),TEXT("DZDrawQA"));
            const bool ProfileView=FParse::Param(FCommandLine::Get(),TEXT("DZProfileQA"));
            // Keep the entire shot in frame as the monster closes the gap.
            if(BowView && DuelTarget.IsValid() && FParse::Param(FCommandLine::Get(),TEXT("DZBowFightQA"))){
                const bool ImpactView=FParse::Param(FCommandLine::Get(),TEXT("DZBowImpactQA"));
                const FVector TargetDelta=DuelTarget->GetActorLocation()-GetActorLocation();
                CameraBoom->SetWorldRotation(FRotator(ImpactView?-10.:-7.,Facing.Yaw-(ImpactView?65.:90.),0));
                CameraBoom->TargetOffset=TargetDelta*(ImpactView?.95:.5)+FVector(0,0,ImpactView?0.:22.);
                CameraBoom->TargetArmLength=ImpactView?395.f:float(TargetDelta.Size2D()*.88+165.);
                CameraBoom->bDoCollisionTest=false;
                FollowCamera->SetFieldOfView(63.f);
                return;
            }
            if(BowView && FParse::Param(FCommandLine::Get(),TEXT("DZQuiverQA"))){
                CameraBoom->SetWorldRotation(FRotator(-14.,Facing.Yaw-43.,0));
                CameraBoom->TargetOffset=Facing.RotateVector(FVector(-7,12,58));
                CameraBoom->TargetArmLength=183.f;
                CameraBoom->bDoCollisionTest=false;
                FollowCamera->SetFieldOfView(56.f);
                return;
            }
            if(ProfileView){
                CameraBoom->SetWorldRotation(FRotator(-6.,Facing.Yaw-90.,0));
                CameraBoom->TargetOffset=Facing.RotateVector(BowView?FVector(25,0,34):FVector(64,0,9));
                CameraBoom->TargetArmLength=BowView?382.f:396.f;
                CameraBoom->bDoCollisionTest=false;
                FollowCamera->SetFieldOfView(60.f);
                return;
            }
            if(BowView){
                const bool WideDraw=FParse::Param(FCommandLine::Get(),TEXT("DZDrawWide"));
                CameraBoom->SetWorldRotation(FRotator(WideDraw?-6.:-12.,Facing.Yaw-(WideDraw?104.:125.),0));
                CameraBoom->TargetOffset=WideDraw?Facing.RotateVector(FVector(36,0,55)):GripFocus;
                CameraBoom->TargetArmLength=WideDraw?149.f:58.f;
                CameraBoom->bDoCollisionTest=false;
                FollowCamera->SetFieldOfView(WideDraw?46.f:42.f);
                return;
            }
            const bool LeftView=FParse::Param(FCommandLine::Get(),TEXT("DZLeftGrip"));
            const double Orbit=FMath::SmoothStep(185.,340.,double(DuelFrame));
            CameraBoom->SetWorldRotation(FRotator(LeftView?-21.:-17.,LeftView?GripShieldYaw-53.-24.*Orbit:Facing.Yaw-66.-71.*Orbit,0));
            CameraBoom->TargetOffset=GripFocus;
            CameraBoom->TargetArmLength=LeftView?26.f:64.f;
            CameraBoom->bDoCollisionTest=false;
            FollowCamera->SetFieldOfView(LeftView?59.f:39.f);
            return;
        }
        // Frame the approach from the flank, then widen to include the player.
        if(Training && DuelFrame>0 && GetNetMode()==NM_Standalone &&
            FParse::Param(FCommandLine::Get(),TEXT("DZBeastFilm"))){
            if(DuelTarget.IsValid()){
                const FVector ToEnemy=DuelTarget->GetActorLocation()-GetActorLocation();
                const double Close=1.-FMath::SmoothStep(230.,540.,ToEnemy.Size2D());
                const double Turn=FMath::SmoothStep(145.,218.,double(DuelFrame));
                const double Angle=SelectedMonster==1?-90.:(SelectedMonster==0?-63.:-116.);
                CameraBoom->SetWorldRotation(FRotator(SelectedMonster==0?-15.:-6.,
                    Facing.Yaw+FMath::Lerp(-90.,Angle,Turn),0));
                CameraBoom->TargetOffset=ToEnemy*(1.-.5*Close)+FVector(0,0,SelectedMonster==0?-12.+18.*Close:14.);
                CameraBoom->TargetArmLength=float((SelectedMonster==0?345.:465.)+105.*Close);
                CameraBoom->bDoCollisionTest=false;
                FollowCamera->SetFieldOfView(62.f);
            }
            return;
        }
        // Optional reverse angle for standalone shield footage only.
        const bool ReverseShield=Training && GetNetMode()==NM_Standalone &&
            FParse::Param(FCommandLine::Get(),TEXT("DuelQA")) &&
            FParse::Param(FCommandLine::Get(),TEXT("ShieldFront"));
        CameraBoom->SetWorldRotation(FRotator(-7.,Facing.Yaw+(ReverseShield?124.:-78.),0));
        // Sweep from inside our own capsule. An offset pivot can be inside the
        // opponent at close range and retract the entire boom into its mesh.
        CameraBoom->TargetOffset=FVector(0,0,20);
        CameraBoom->SocketOffset=FVector(0,ReverseShield?-62.:88.,0);
        CameraBoom->TargetArmLength=FMath::Max(485.f,TargetCameraDistance);
        FollowCamera->SetFieldOfView(ReverseShield?49.f:67.f);
        return;
    }
    if(EyeView()){
        CameraBoom->TargetArmLength=0.f;
        CameraBoom->TargetOffset=GetPawnViewLocation()-GetActorLocation();
        if(Evasion.remaining>0)CameraBoom->TargetOffset.Z-=(Evasion.roll?58.:14.)*FMath::Sin(PI*Evasion.phase());
        FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView,TargetEyeFov,DeltaSeconds,SurvivalCameraZoom::Response));
        return;
    }
    FollowCamera->SetFieldOfView(SurvivalCameraZoom::DefaultFov);
    CameraBoom->TargetOffset=FVector(0,0,bClimbing?0.:(RidingDemo?98.:(WalkDemo?50.:HouseOrigin.IsNearlyZero()?0.:52.)));
    {
        float Distance=10000.f;
        for(TActorIterator<ASurvivalSceneryActor> It(GetWorld()); It; ++It)
            Distance=FMath::Min(Distance,It->DoorDistance(GetActorLocation()));
        const float Arm=CameraBoom->TargetArmLength>0.f?CameraBoom->TargetArmLength:
            SurvivalCameraZoom::DoorTarget(TargetCameraDistance,Distance);
        CameraBoom->TargetArmLength=Distance<425.f || Arm<SurvivalCameraZoom::MinDistance
            ? SurvivalCameraZoom::DoorAdvance(Arm,TargetCameraDistance,Distance,DeltaSeconds)
            : SurvivalCameraZoom::Advance(Arm,TargetCameraDistance,DeltaSeconds);
    }
}

/** Remembers that sprinting is requested by the player. */
void ASurvivalCharacter::StartSprint() { if(!bClimbing && !bInventoryOpen && !bCrouchHeld && !bIsCrouched) bSprintHeld = true; }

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
    if(BuildPointer() || Atlas || bTownPanel) return;
    if(ForwardIntent(DzWorld::Intent::Interact)) return;
    if(bInventoryOpen || !Inventory || !Vitals || Vitals->GetVitals().Health<=0.f) return;
    if(RetrieveArrows())return;
    if(RetryGear())return;
    if(InteractLadder())return;
    if(auto* Light=SwingPiece(); Light && Light->GetPiece()==SurvivalBuild::Piece::Candelabra){
        Light->SetCandle(!Light->IsLit());
        Inventory->SetNotice(Light->IsLit()?TEXT("Zapalono świece."):TEXT("Zgaszono świece."));
        return;
    }
    AActor* Target=FindInteractionTarget();
    if(auto* Frame=Cast<ASurvivalBuildActor>(Target); Frame && SurvivalBuild::Doorway(Frame->GetPiece()) && GetNetMode()==NM_Standalone){
        Frame->ToggleDoor();return;
    }
    if(auto* Secret=Cast<ASurvivalMineSecretDoor>(Target)){Inventory->SetNotice(Secret->TryOpen());return;}
    if(auto* Cache=Cast<ASurvivalMineCache>(Target)){Inventory->SetNotice(Cache->Collect(*Inventory));return;}
    if(auto* Lift=Cast<ASurvivalMineLift>(Target)) {Inventory->SetNotice(Lift->TryOperate(*this));return;}
    if(auto* Door=Cast<ASurvivalBuildActor>(Target); Door && SurvivalBuild::Doorway(Door->GetPiece()) && HasAuthority()){
        Door->AddActorWorldRotation(FRotator(0,90,0));return;
    }
    if(auto* Node=Cast<ASurvivalHarvestActor>(Target)) {
        const auto Before=Inventory->GetStory().GetStage();
        const FString Message=Node->Collect(*Inventory);
        if(Inventory->GetStory().GetStage()==Before) Inventory->SetNotice(Message);
    } else if(auto* Resource=Cast<ASurvivalResourceActor>(Target)) Resource->Collect(Inventory);
    else {
        auto* Guide=Cast<ASurvivalMentorActor>(Target);
        if(!Guide) Guide=FindNearbyMentor();
        if(Guide){ Guide->Respond();Inventory->TalkToMentor(); }
    }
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
    const auto Type=bBuildMode?ESurvivalItem::StoneHammer:Inventory->GetActiveVisualItem(ActiveWeaponSlot,EquippedTool);
    const bool Boxing=DuelTarget.IsValid() && CombatWeapon()==SurvivalInventory::Item::Fists;
    const bool Visible=IsLocallyControlled() && !bClimbing && !bInventoryOpen && !BuildPointer() && Vitals->GetVitals().Health>0.f && (Boxing || Type!=ESurvivalItem::None);
    const int32 ID=Boxing?int32(SurvivalInventory::Item::Fists):static_cast<int32>(Type);
    const auto GuardItem=static_cast<SurvivalInventory::Item>(Inventory->GetWorn(int32(SurvivalEquipment::Slot::Shield)));
    const bool RegionalGuard=SurvivalInventory::LocalShield(GuardItem);
    const bool ShowShield=Visible && SurvivalEquipmentVisual::AllowsShield(static_cast<SurvivalInventory::Item>(Type)) &&
        SurvivalInventory::IsShield(GuardItem);
    if(ShowShield!=bShieldShown || ShieldGuard.gear!=GuardItem) {
        ShieldGuard.gear=GuardItem;
        RegionalShield->SetVisibility(ShowShield && RegionalGuard);
        if(ShowShield && RegionalGuard)DzForge::Shield(*RegionalShield,0,GuardItem);
        bShieldShown=ShowShield;
        ShieldLift=0;ShieldGuard.lower();
        OffhandShield->SetVisibility(ShowShield && !RegionalGuard && SurvivalArt::ApplyEquipment(*OffhandShield,
            SurvivalInventory::Item::WoodenShield,FVector(72,-50,-32),FRotator(-9,24,0),1.,true));
        ShieldRest=OffhandShield->GetRelativeLocation();
    }
    const auto Item=static_cast<SurvivalInventory::Item>(Type);
    const bool Regional=SurvivalInventory::LocalBow(Item);
    const int BowTier=SurvivalInventory::BowRank(Item);
    const bool BowActive=Visible && SurvivalInventory::IsBow(Item);
    // Update the string and quiver even when the cached equipment ID stays unchanged.
    if(BowActive && !RestBow){
        DrawStave=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/SurvivalArt/EquipmentLibrary/Lesnik/SM_Stave_F4.SM_Stave_F4"),nullptr,LOAD_NoWarn);
        RestBow=SurvivalArt::FindEquipment(SurvivalInventory::Item::HuntingBow);
        for(auto* Line:{StringTop.Get(),StringBottom.Get()}){
            Line->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
            Line->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SurvivalArt/EquipmentLibrary/Lesnik/M_DZ_Len.M_DZ_Len")));
        }
        BackQuiver->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/SurvivalArt/EquipmentLibrary/Lesnik/SM_Quiver_F4.SM_Quiver_F4"),nullptr,LOAD_NoWarn));
        NockedArrow->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/SurvivalArt/EquipmentLibrary/Lesnik/SM_Arrow_F4.SM_Arrow_F4"),nullptr,LOAD_NoWarn));
    }
    if(BowActive && Regional && (LastVisualItem!=ID || !bLastVisualVisible)){
        DzForge::Archery(*ForgeHeld,0,BowTier,DzForge::ArchPart::Bow);
        DzForge::Archery(*BowCase,0,BowTier,DzForge::ArchPart::Case);
        DzForge::Archery(*DrawArrow,0,BowTier,DzForge::ArchPart::Shaft);
        ForgeHeld->SetRelativeLocationAndRotation(FVector(76,41,-14),FRotator(-8,0,-6));
    }
    BowCase->SetVisibility(BowActive && Regional && WalkDemo && !RidingDemo);
    BackQuiver->SetVisibility(BowActive && !Regional && WalkDemo && !RidingDemo && BackQuiver->GetStaticMesh());
    const bool Drawing=BowActive && EyeView() && Attack.Mode==DzCombat::Phase::Draw &&
        LastVisualItem==ID && bLastVisualVisible && (Regional || (DrawStave && RestBow && NockedArrow->GetStaticMesh())) &&
        AmmoSlot(SurvivalInventory::Item::HuntingBow)!=INDEX_NONE;
    const auto NockMotion=DzNock::sample(Attack.Mode,Attack.Time,Attack.Power,DzCombat::Stats(Item).Recovery);
    const bool InView=Drawing && Attack.Time>.43f;
    NockedArrow->SetVisibility(InView && !Regional);
    DrawArrow->SetVisibility(InView && Regional);
    // Bring the shaft into the first-person view from above the right shoulder.
    const double Approach=1.-NockMotion.carry;
    const auto FeedRotation=FRotator(-31.*Approach,-19.*Approach,0);
    const FVector FeedOffset(-36.*Approach,21.*Approach,36.*Approach);
    const auto FeedArrow=[&](FVector Point){
        const auto Entry=Point+FeedOffset;
        if(Regional)DrawArrow->SetRelativeLocationAndRotation(Entry,FeedRotation);
        else NockedArrow->SetRelativeLocationAndRotation(Entry+FeedRotation.RotateVector(FVector(38.,0.,0.)),FeedRotation);
    };
    const bool StringVisible=Drawing || (Regional && BowActive && EyeView());
    StringTop->SetVisibility(StringVisible);
    StringBottom->SetVisibility(StringVisible);
    if(Regional && StringVisible){
        const auto Upper=ForgeHeld->GetRelativeTransform().TransformPosition(DzForge::BowTip(BowTier,true));
        const auto Lower=ForgeHeld->GetRelativeTransform().TransformPosition(DzForge::BowTip(BowTier,false));
        const FVector Tail=Drawing?FVector(62.-36.*NockMotion.pull,38.5,-6.):(Upper+Lower)*.5;
        FeedArrow(Tail);
        for(auto* Line:{StringTop.Get(),StringBottom.Get()}){
            const auto Tip=Line==StringTop.Get()?Upper:Lower;
            const auto Delta=Tip-Tail;
            Line->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromZ(Delta).ToQuat(),(Tail+Tip)*.5,FVector(.003,.003,Delta.Size()/100.)));
        }
    }else if(Drawing){
        if(HeldVisual->GetStaticMesh()!=DrawStave) HeldVisual->SetStaticMesh(DrawStave);
        const FVector Tail(64.-38.*NockMotion.pull,38.5,-6.);
        FeedArrow(Tail);
        for(auto* Line:{StringTop.Get(),StringBottom.Get()}){
            const auto Tip=HeldVisual->GetRelativeTransform().TransformPosition(FVector(17.85,0,Line==StringTop.Get()?63.:-63.));
            const auto Delta=Tip-Tail;
            Line->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromZ(Delta).ToQuat(),(Tail+Tip)*.5,FVector(.0024,.0024,Delta.Size()/100.)));
        }
    }else if(RestBow && DrawStave && HeldVisual->GetStaticMesh()==DrawStave) HeldVisual->SetStaticMesh(RestBow);
    if(LastVisualItem==ID && bLastVisualVisible==Visible) return;
    LastVisualItem=ID;bLastVisualVisible=Visible;
    ForgeHeld->SetVisibility(false);
    HeldVisual->SetVisibility(false);HeldFallback->SetVisibility(false);
    GripHand->SetVisibility(false);GripSleeve->SetVisibility(false);
    LeftFist->SetVisibility(false);LeftSleeve->SetVisibility(false);
    if(!Visible) return;
    if(Boxing || Item==SurvivalInventory::Item::WarChain){
        const auto Reference=SurvivalInventory::Item::WoodenSword;
        if(SurvivalArt::ApplyEquipment(*HeldVisual,Reference,FVector(83,38,-17),FRotator(-20,-22,-9),1.,true)
            && SurvivalArt::FitGrip(*GripHand,*GripSleeve,*HeldVisual,Reference)){
            GripHand->SetRelativeLocation(FVector(55,24,-19));
            if(Boxing && SurvivalArt::FitGrip(*LeftFist,*LeftSleeve,*HeldVisual,Reference)){
                LeftFist->SetRelativeScale3D(LeftFist->GetRelativeScale3D()*FVector(1,-1,1));
                LeftFist->SetVisibility(true);LeftSleeve->SetVisibility(true);
            }
            GripHand->SetVisibility(true);GripSleeve->SetVisibility(true);
        }
        HeldVisual->SetVisibility(false);
        if(!Boxing){
            ChainSettled=false;
            ForgeHeld->SetRelativeLocationAndRotation(FVector(55,24,-19),FRotator(0,0,0));
            ForgeHeld->SetVisibility(true);
        }
        return;
    }
    if(Regional){
        const auto Reference=SurvivalInventory::Item::HuntingBow;
        if(SurvivalArt::ApplyEquipment(*HeldVisual,Reference,FVector(82,41,-14),FRotator(-8,0,-6),1.,true)
            && SurvivalArt::FitGrip(*GripHand,*GripSleeve,*HeldVisual,Reference)){
            GripHand->SetVisibility(true);
            GripSleeve->SetVisibility(true);
        }
        ForgeHeld->SetVisibility(true);
        return;
    }
    if(SurvivalInventory::LocalWeapon(Item)){
        FVector Anchor(74,34,-32);
        const auto Reference=SurvivalInventory::Item::WoodenSword;
        if(SurvivalArt::ApplyEquipment(*HeldVisual,Reference,FVector(83,38,-17),FRotator(-20,-22,-9),1.,true)
            && SurvivalArt::FitGrip(*GripHand,*GripSleeve,*HeldVisual,Reference)){
            GripHand->SetVisibility(true);
            GripSleeve->SetVisibility(true);
            Anchor=GripHand->GetRelativeLocation();
        }
        const int Tier=SurvivalInventory::Grade(Item);
        DzForge::Weapon(*ForgeHeld,0,Item,FVector::ZeroVector,Tier==2||Tier==7?.72:.88);
        ForgeHeld->SetRelativeLocationAndRotation(Anchor,FRotator(-23,-15,12));
        ForgeHeld->SetVisibility(true);
        return;
    }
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
    return DuelTarget.IsValid()?TEXT("Pięści"):TEXT("Puste ręce");
}
/** Returns the targeted resource's current state for the HUD. */
FString ASurvivalCharacter::GetHarvestPrompt() const
{
    if(bClimbing)return FMath::Abs(LadderState.Pos-std::round(LadderState.Pos/DzLadder::Spacing)*DzLadder::Spacing)<=.5 ? TEXT("W/S climb | E exit at landing") : TEXT("W/S climb | stop at landing to exit");
    const auto Arrows=RecoveryPrompt();
    if(!Arrows.IsEmpty())return Arrows;
    if(NearbyLadder())return TEXT("[E] Climb ladder");
    AActor* Focus=FindInteractionTarget();
    if(const auto* Part=SwingPiece()){
        const int Limit=SurvivalBuild::Strength(Part->GetPiece(),Part->Surface());
        if(Part->GetPiece()==SurvivalBuild::Piece::Candelabra)
            return FString::Printf(TEXT("E   %s     |     %d / %d HP"),Part->IsLit()?TEXT("Zgaś świece"):TEXT("Zapal świece"),Limit-Part->Wear,Limit);
        if(SurvivalBuild::Doorway(Part->GetPiece())) return FString::Printf(TEXT("E   Drzwi    |    %d / %d HP"),Limit-Part->Wear,Limit);
        return FString::Printf(TEXT("Stan %d / %d   |   5 Topór   6 Kilof   LPM Uderz   B + H Napraw"),Limit-Part->Wear,Limit);
    }
    if(auto* Secret=Cast<ASurvivalMineSecretDoor>(Focus))return Secret->Describe();
    if(auto* Cache=Cast<ASurvivalMineCache>(Focus))return Cache->Describe();
    if(auto* Lift=Cast<ASurvivalMineLift>(Focus)) return Lift->Describe();
    if(auto* Node=Cast<ASurvivalHarvestActor>(Focus)) return Node->Describe();
    if(auto* Drop=Cast<ASurvivalResourceActor>(Focus)) {
        const auto Type=Drop->ItemType!=ESurvivalItem::None?Drop->ItemType:
            (Drop->WaterRestore>0.f && Drop->FoodRestore<=0.f?ESurvivalItem::Water:ESurvivalItem::Food);
        return FString::Printf(TEXT("[E] Pick up %d x %s"),Drop->Quantity,*USurvivalInventoryComponent::PieceName(Drop->RegionalId?SurvivalInventory::Item(Drop->RegionalId):SurvivalInventory::Item(Type)));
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
        Inventory->SetNotice(TEXT("Weapon equipped - combat not implemented yet")); return;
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
    if(!Node && (Tool==SurvivalHarvest::Tool::Axe || Tool==SurvivalHarvest::Tool::Pickaxe)) StrokeTarget=SwingPiece();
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
        const bool Home=FParse::Param(FCommandLine::Get(),TEXT("Dom50"));
        const FVector Site=GetActorLocation()+Forward*(I<2?350.f:620.f)+Right*(Home?(I==4?-830.f:I%2==0?-625.f:620.f):(I==4?-430.f:I%2==0?-180.f:180.f));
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
        if(auto* Guide=World->SpawnActor<ASurvivalMentorActor>(Position,FRotator(0,(Origin-Position).Rotation().Yaw,0))){
            if(!DzMineExplore::IsTestWorld(World))
                Guide->StartTour(Origin,Forward,Right,FParse::Param(FCommandLine::Get(),TEXT("Dom50")));
            return;
        }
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
    if(HeroSheetOpen) ToggleHeroSheet();
    if(bBuildMode) ToggleBuild();
    if(bInventoryOpen) ToggleInventory();
    Atlas=false;bTownPanel=false;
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
    if(HeroSheetOpen) ToggleHeroSheet();
    if(bClimbing || bStartingStyle || MenuVisible) return;
    if(StyleRow>=0) {Appearance=PreviousStyle;StyleRow=-1;bPortrait=false;}
    DragFrom=-1;
    bInventoryOpen=!bInventoryOpen;
    if(bInventoryOpen) {Atlas=false;bTownPanel=false;HeldNode.Reset();FreeBuildCursor=false;Removing=false;bBuildMode=false;bJournalOpen=false;}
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
void ASurvivalCharacter::SelectLeft() { if(MenuVisible){MenuSelection=1-MenuSelection;ConfirmExit=false;return;} if(StyleRow>=0) {EditStyle(0,-1);return;} if(bInventoryOpen) SelectSlot((SelectedSlot+11)%12); }
/** Moves the grid selection right. */
void ASurvivalCharacter::SelectRight() { if(MenuVisible){MenuSelection=1-MenuSelection;ConfirmExit=false;return;} if(StyleRow>=0) {EditStyle(0,1);return;} if(bInventoryOpen) SelectSlot((SelectedSlot+1)%12); }
/** Moves the grid selection up by one row. */
void ASurvivalCharacter::SelectUp() { if(MenuVisible){MenuSelection=1-MenuSelection;ConfirmExit=false;return;} if(StyleRow>=0) {EditStyle(-1,0);return;} if(bInventoryOpen) SelectSlot((SelectedSlot+8)%12); }
/** Moves the grid selection down by one row. */
void ASurvivalCharacter::SelectDown() { if(MenuVisible){MenuSelection=1-MenuSelection;ConfirmExit=false;return;} if(StyleRow>=0) {EditStyle(1,0);return;} if(bInventoryOpen) SelectSlot((SelectedSlot+4)%12); }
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
    if(bBuildMode || MenuVisible || Atlas || bTownPanel) return;
    if(ForwardIntent(DzWorld::Intent::Use,SelectedSlot,bInventoryOpen?1:0)) return;
    if(StyleRow>=0) return;
    if(!Inventory || !Vitals || Vitals->GetVitals().Health<=0.f) return;
    if(bInventoryOpen && SurvivalEquipment::EquipmentSlot(Inventory->GetSlot(SelectedSlot).Type)!=SurvivalEquipment::Slot::Count) {
        if(Inventory->Equip(SelectedSlot)) RefreshPreview();
        return;
    }
    Inventory->UseItem(SelectedSlot,Vitals);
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
    Pickup->ItemType=static_cast<ESurvivalItem>(SurvivalInventory::BasePiece(Stack.Type));
    if(SurvivalInventory::HarnessRank(Stack.Type)>=0)Pickup->RegionalId=int32(Stack.Type);
    Pickup->Quantity=Quantity;
    Pickup->RefreshAppearance();
    if(!Inventory->RemoveItem(SelectedSlot,Quantity)) { Pickup->Destroy(); return; }
    Inventory->SetNotice(FString::Printf(TEXT("Dropped %d x %s"),Quantity,*USurvivalInventoryComponent::PieceName(Stack.Type)));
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

/** The belt uses left Alt in world view. Panels own the pointer automatically. */
void ASurvivalCharacter::FieldInput()
{
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC)return;
    if(!Atlas){MapChoice.Focus=-1;Workshop=false;}
    BeltPointer=!MenuVisible && !HeroSheetOpen && !bInventoryOpen && !bBuildMode && !bStartingStyle &&
        !Atlas && !bTownPanel && !DuelTarget.IsValid() && PC->IsInputKeyDown(EKeys::LeftAlt);
    const bool Capture=Atlas || bTownPanel || BeltPointer;
    if(Capture!=FieldCaptured){
        FieldCaptured=Capture;
        HeldNode.Reset();
        BuilderInput();
    }
    if(!bInventoryOpen || StyleRow>=0 || MenuVisible || HeroSheetOpen) DragFrom=-1;
}

/** Keep item selection and combat equipment consistent with the number keys. */
void ASurvivalCharacter::BeltSelect(int32 Key)
{
    if(Key<=0 || Key>8)return;
    if(Key<=4){EquipHands();SelectSlot(Key-1);return;}
    if(bInventoryOpen)ToggleInventory();
    if(Key==5)EquipAxe();
    if(Key==6)EquipPickaxe();
    if(Key==7)EquipWeapon();
    if(Key==8)EquipBackupWeapon();
}

/** Route one press. Background presses must not attack through a visible overlay. */
bool ASurvivalCharacter::FieldPress()
{
    DragFrom=-1;
    FieldInput();
    if(!FieldCaptured && (!bInventoryOpen || StyleRow>=0))return false;
    auto* PC=Cast<APlayerController>(Controller);
    float X=0,Y=0;
    if(!PC || !Inventory || !Vitals || Vitals->GetVitals().Health<=0 || !PointerXY(X,Y))return true;
    int32 W=0,H=0;
    PC->GetViewportSize(W,H);
    const DzFieldUI::Mouse M{X,Y,float(W),float(H)};
    if(Atlas){
        if(Workshop){
            const auto Panel=M.Board(1050,800,400,280);
            if(ArmourTab){
                if(Panel.In(0,98,335,6*DzExpedition::RowHeight)){
                    ArmourRow=int((Panel.Y-98)/DzExpedition::RowHeight); WorkshopNote.Reset();
                }else if(Panel.In(372,444,433,54))MakeRegional();
                else if(Panel.In(0,525,340,50))ArmourTab=0;
                return true;
            }
            if(Panel.In(0,98,335,DzExpedition::Recipes*DzExpedition::RowHeight)){RecipeChoice=int((Panel.Y-98)/DzExpedition::RowHeight);WorkshopNote.Reset();}
            else if(Panel.In(372,444,433,54))MakeRegional();
            else if(Panel.In(0,525,340,50))Workshop=false;
            return true;
        }
        const int Pick=M.Map();
        MapChoice.Focus=-1;
        if(DzFieldUI::MapSelection::Cell(Pick))MapChoice.Toggle(Pick);
        else if(Pick>=100 && Pick<=103)Survey=Survey==Pick-98?0:Pick-98;
        else if(Pick==104){Atlas=false;FieldInput();}
        else if(Pick==105)Survey=(Survey+1)%6;
        return true;
    }
    if(bTownPanel){
        switch(M.Market()){
            case 0:TownAction=int(DzWorld::Action::Sell);break;
            case 1:TownAction=int(DzWorld::Action::Buy);break;
            case 2:UseTown();break;
            case 3:NextTown();break;
            case 4:NextGoods();break;
            case 5:TownAction=int(DzWorld::Action::Sell);break;
            case 6:ToggleTown();break;
            default:break;
        }
        return true;
    }
    const int Key=M.Belt();
    if(Key)BeltSelect(Key);
    return Key!=0 || BeltPointer;
}

/** Commit one move or equip request, never subtracting a stack during drag. */
void ASurvivalCharacter::FieldRelease()
{
    const int From=DragFrom;
    DragFrom=-1;
    if(From<0 || !bInventoryOpen || MenuVisible || StyleRow>=0 || !Inventory || !Vitals || Vitals->GetVitals().Health<=0)return;
    auto* PC=Cast<APlayerController>(Controller);
    float X=0,Y=0;
    if(!PC || !PointerXY(X,Y))return;
    int32 W=0,H=0;
    PC->GetViewportSize(W,H);
    const int Key=DzFieldUI::Mouse{X,Y,float(W),float(H)}.Belt();
    const auto Item=Inventory->GetSlot(From);
    if(!Key || int(Item.Type)!=DragType || Item.Count!=DragCount)return;
    MarkedSlot=-1;
    if(!DzFieldUI::Accept(Key,Item)){Inventory->SetNotice(TEXT("Ten przedmiot nie pasuje do skrótu."));return;}
    if(Key<=4){
        if(From==Key-1)return;
        if(ForwardIntent(DzWorld::Intent::Move,From,Key-1) || Inventory->MoveItem(From,Key-1))SelectSlot(Key-1);
        return;
    }
    const int Target=int(SurvivalEquipment::QuickGear(Key));
    if(!ForwardIntent(DzWorld::Intent::Equip,From,Target) && Inventory->EquipTo(From,Target))RefreshPreview();
}

/** Selects a visible inventory cell by clicking on the Canvas HUD. */
void ASurvivalCharacter::InventoryClick()
{
    if(HeroSheetOpen){if(SheetVisible())ReadTreePointer(true);return;}
    if(MenuVisible){MenuAction(PanelHit(true));return;}
    if(FieldPress())return;
    if(bClimbing)return;
    if(!bInventoryOpen) {
        if(bBuildMode) BuildClick();
        else {
            if(TryCombat()) return;
            HeldNode=Cast<ASurvivalHarvestActor>(FindInteractionTarget());
            SwingTool();
        }
        return;
    }
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC) return;
    auto* HUD=Cast<ASurvivalHUD>(PC->GetHUD());
    float X=0.f,Y=0.f;
    if(!HUD || !PointerXY(X,Y)) return;
    if(!Inventory || !Vitals || Vitals->GetVitals().Health<=0.f) return;
    if(StyleRow>=0) {
        int32 Choice=-1;
        const int32 Row=HUD->StyleAt(X,Y,StyleRow,Choice);
        if(Row>=0)ChooseStyle(Row,Choice);
        else if(HUD->IsPreviewAt(X,Y))RotatePreview();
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
    const int32 Picked=HUD->InventorySlotAt(X,Y);
    SelectSlot(Picked);
    if(Picked>=0){
        const auto Item=Inventory->GetSlot(Picked);
        if(Item.Count>0){DragFrom=Picked;DragType=int(Item.Type);DragCount=Item.Count;}
    }
}
/** Right-click studies an eligible recipe or unequips an occupied equipment slot. */
void ASurvivalCharacter::InventoryUnequipClick()
{
    if(HeroSheetOpen){ToggleHeroSheet();return;}
    if(MenuVisible)return;
    if(Atlas || bTownPanel){Atlas=false;bTownPanel=false;FieldInput();return;}
    if(BeltPointer || DragFrom>=0){DragFrom=-1;return;}
    if(bBuildMode && GetNetMode()==NM_Standalone){if(BuildPointer()) OpenPlans(false); else Removing=!Removing;return;}
    if(StyleRow>=0) return;
    if(!bInventoryOpen || !Inventory || !Vitals || Vitals->GetVitals().Health<=0.f) return;
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC) return;
    auto* HUD=Cast<ASurvivalHUD>(PC->GetHUD());
    float X=0.f,Y=0.f;
    if(!HUD || !PointerXY(X,Y)) return;
    const int32 Target=HUD->EquipmentSlotAt(X,Y);
    if(Target>=0 && (ForwardIntent(DzWorld::Intent::Remove,Target) || Inventory->Unequip(Target))) {RefreshPreview();return;}
    const int32 Recipe=HUD->RecipeAt(X,Y);
    if(Recipe>=0) {if(!ForwardIntent(DzWorld::Intent::Learn,Recipe,1)) Inventory->LearnRecipe(Recipe);return;}
    const int32 Cell=HUD->InventorySlotAt(X,Y);
    if(Cell>=0) {MarkedSlot=-1;SelectSlot(Cell);UseSelected();}
}
/** Avoids turning the world camera while selecting items. */
void ASurvivalCharacter::LookYaw(float Value) { if(!FieldCaptured && !SheetVisible() && !bInventoryOpen && !BuildPointer() && !MenuVisible) AddControllerYawInput(Value); }
/** Avoids tilting the world camera while selecting items. */
void ASurvivalCharacter::LookPitch(float Value) { if(!FieldCaptured && !SheetVisible() && !bInventoryOpen && !BuildPointer() && !MenuVisible) AddControllerPitchInput(Value); }
/** Avoids jumping while the backpack is open. */
void ASurvivalCharacter::TryJump() { if(!bClimbing && !bInventoryOpen && !bCrouchHeld && !bIsCrouched) Jump(); }

/** Splits a selected stack while the backpack is open. */
void ASurvivalCharacter::SplitSelected() { if(StyleRow<0 && bInventoryOpen && Inventory && !ForwardIntent(DzWorld::Intent::Split,SelectedSlot)) Inventory->SplitItem(SelectedSlot); }


/** Toggles construction without interfering with inventory selection. */
/** Keep the same input mode after leaving the menu, backpack or creator. */
void ASurvivalCharacter::BuilderInput()
{
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC) return;
    const bool Cursor=FieldCaptured || SheetVisible() || MenuVisible || bInventoryOpen || BuildPointer();
    PC->bShowMouseCursor=Cursor;
    if(Cursor){
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PC->SetInputMode(Mode);
    }else PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
}

/** Pause only the local game and preserve the creator's own pause. */
void ASurvivalCharacter::EscapeMenu()
{
    if(HeroSheetOpen){ToggleHeroSheet();return;}
    if(!MenuVisible && (Atlas || bTownPanel)){
        Atlas=false;bTownPanel=false;FieldInput();return;
    }
    if(GetNetMode()!=NM_Standalone) return;
    if(BuildPointer() && !MenuVisible){OpenPlans(false);return;}
    MenuVisible=!MenuVisible;
    MenuSelection=0;ConfirmExit=false;
    if(MenuVisible){
        bSprintHeld=false;HeldNode.Reset();
        MenuPaused=!UGameplayStatics::IsGamePaused(this) && UGameplayStatics::SetGamePaused(this,true);
    }else if(MenuPaused){
        UGameplayStatics::SetGamePaused(this,false);MenuPaused=false;
    }
    BuilderInput();
}

/** Require a second deliberate activation before discarding session progress. */
void ASurvivalCharacter::MenuAction(int32 Button)
{
    if(Button==0) {EscapeMenu();return;}
    if(Button!=1) return;
    MenuSelection=1;
    if(!ConfirmExit){ ConfirmExit=true; return; }
    UKismetSystemLibrary::QuitGame(this,Cast<APlayerController>(Controller),EQuitPreference::Quit,false);
}

/** Hit test the same scaled rectangle as the HUD. */
int32 ASurvivalCharacter::PanelHit(bool Menu) const
{
    const auto* PC=Cast<APlayerController>(Controller);
    float X=0,Y=0;int32 W=0,H=0;
    if(!PC || (!Menu && !BuildPointer()) || !PointerXY(X,Y)) return -1;
    PC->GetViewportSize(W,H);
    const FDZPanel G(W,H,Menu);
    return Menu?G.Button(X,Y):G.Row(X,Y,PageIndex);
}

/** Provide a deterministic pointer to the opt-in packaged QA run. */
bool ASurvivalCharacter::PointerXY(float& X,float& Y) const
{
    if(TestPointer.X>=0){X=TestPointer.X;Y=TestPointer.Y;return true;}
    const auto* PC=Cast<APlayerController>(Controller);
    return PC && PC->GetMousePosition(X,Y);
}

/** Ray through the world pointer or the locked camera reticle. */
bool ASurvivalCharacter::BuildRay(FVector& Origin,FVector& Dir) const
{
    if(!FollowCamera) return false;
    Origin=FollowCamera->GetComponentLocation();Dir=FollowCamera->GetForwardVector();
    if(BuildPointer()){
        if(PanelHit(false)!=-1) return false;
        float X,Y;
        auto* PC=Cast<APlayerController>(Controller);
        if(PC && PointerXY(X,Y)) return PC->DeprojectScreenPositionToWorld(X,Y,Origin,Dir);
    }
    return true;
}

/** Toggle the local construction hammer and restore normal input on exit. */
void ASurvivalCharacter::ToggleBuild()
{
    if(HeroSheetOpen) ToggleHeroSheet();
    if(bClimbing || bInventoryOpen || MenuVisible) return;
    Strip=1;
    bBuildMode=!bBuildMode;
    bJournalOpen=false;bTownPanel=false;HeldNode.Reset();
    FreeBuildCursor=false;Removing=false;
    if(bBuildMode){WalkDemo=false;RidingDemo=false;}
    BuilderInput();
}

/** Keep the last accepted recipe when the catalogue is dismissed. */
void ASurvivalCharacter::OpenPlans(bool Show)
{
    if(!bBuildMode || MenuVisible || bInventoryOpen) return;
    FreeBuildCursor=Show;
    PlanKeyboard=false;PlanPointer=FVector2D(-1,-1);
    if(Show) {HeldNode.Reset();bSprintHeld=false;}
    FocusRecipe=int32(BuildPiece);
    PageIndex=FDZPanel::PageOf(FocusRecipe);
    BuilderInput();
}

/** Picking a plan never charges resources or spawns an object. */
void ASurvivalCharacter::ChoosePlan(int32 Id)
{
    if(Id<0 || Id>=int32(SurvivalBuild::Piece::Count)) return;
    BuildPiece=static_cast<SurvivalBuild::Piece>(Id);
    Removing=false;
    if(BuildPointer()) OpenPlans(false);
}

/** Switch category and focus its first valid entry. */
void ASurvivalCharacter::ShiftPage(int32 Step)
{
    PlanKeyboard=true;
    PageIndex=(PageIndex+Step+5)%5;
    FocusRecipe=FDZPanel::Recipe(PageIndex,0);
}

/** Navigation in the list stays within the current category. */
void ASurvivalCharacter::ShiftPlan(int32 Step)
{
    PlanKeyboard=true;
    if(BuildPointer()){
        const int32 Count=9;
        for(int32 I=0;I<Count;++I) if(FDZPanel::Recipe(PageIndex,I)==FocusRecipe){
            FocusRecipe=FDZPanel::Recipe(PageIndex,(I+Step+Count)%Count);break;
        }
    }else{
        const int32 Count=int32(SurvivalBuild::Piece::Count);
        ChoosePlan((int32(BuildPiece)+Count+Step)%Count);
    }
}

/** First-person picking and removal share reach and ownership checks. */
ASurvivalBuildActor* ASurvivalCharacter::AimedPiece() const
{
    FVector Origin,Dir;
    if(!GetWorld() || BuildPointer() || !BuildRay(Origin,Dir)) return nullptr;
    FHitResult Hit;
    FCollisionQueryParams Ray(SCENE_QUERY_STAT(HammerRay),false,this);
    if(!GetWorld()->LineTraceSingleByChannel(Hit,Origin,Origin+Dir*(FVector::Dist(Origin,GetActorLocation())+500.),ECC_Visibility,Ray) ||
       FVector::DistSquared(Hit.ImpactPoint,GetActorLocation())>FMath::Square(500.)) return nullptr;
    auto* Built=Cast<ASurvivalBuildActor>(Hit.GetActor());
    return IsValid(Built) && Built->IsPlayerBuilt()?Built:nullptr;
}

/** Limit available copies by the scarcest required resource. */
int32 ASurvivalCharacter::Affordable(int32 Id) const
{
    return Inventory?Inventory->Copies(static_cast<SurvivalBuild::Piece>(Id),BuildFinish):0;
}

/** Consume all clicks inside the catalogue, including unoccupied space. */
void ASurvivalCharacter::BuildClick()
{
    if(BuildPointer()){
        const int32 Pick=PanelHit(false);
        if(Pick==110) OpenPlans(false);
        else if(Pick>=100 && Pick<105) ShiftPage(Pick-100-PageIndex);
        else if(Pick>=120 && Pick<127){BuildFinish=Pick-120;PlanKeyboard=true;}
        else ChoosePlan(Pick);
        return;
    }
    if(Removing) DemolishBuild();
    else PlaceBuild();
}

/** Keyboard cycling outside the catalogue. */
void ASurvivalCharacter::NextBuild(){if(bBuildMode) ShiftPlan(1);}
/** Turn by a right angle, except when the support determines the facing. */
void ASurvivalCharacter::RotateBuild(){if(bBuildMode && !Removing && !BuildPointer()) BuildQuarter=(BuildQuarter+1)%4;}
/** Compact legend for the active hammer operation. */
FString ASurvivalCharacter::GetBuildHint() const
{
    return Removing?TEXT("LPM  rozbierz     PPM  wróć do budowy     ŚPM  pobierz wzór     B  schowaj"):
        TEXT("LPM  postaw     PPM  rozbiórka     ŚPM  pobierz wzór     R / kółko  obrót     B  schowaj");
}


/** Choose a 2 m bay, its nearest edge or an adjoining bay. Heights come from real supports. */
bool ASurvivalCharacter::FindBuildSite(FVector& Center,FVector& Extent,FQuat& Rotation,const FVector* Requested) const
{
    using P=SurvivalBuild::Piece;
    Center=Extent=FVector::ZeroVector;Rotation=FQuat::Identity;
    FVector Origin,Dir;
    if(!GetWorld() || !BuildRay(Origin,Dir)) return false;
    FCollisionQueryParams Ray(SCENE_QUERY_STAT(BuildSite),false,this);
    FHitResult Hit;
    if(Requested){
        if(!GetWorld()->LineTraceSingleByChannel(Hit,*Requested+FVector(0,0,80),*Requested-FVector(0,0,90),ECC_Visibility,Ray)) return false;
    }else if(!GetWorld()->LineTraceSingleByChannel(Hit,Origin,Origin+Dir*(FVector::Dist(Origin,GetActorLocation())+600.),ECC_Visibility,Ray)) return false;
    const auto* Target=Cast<ASurvivalBuildActor>(Hit.GetActor());
    if((!Target && Hit.ImpactNormal.Z<.7) || Cast<ASurvivalHarvestActor>(Hit.GetActor())) return false;
    if(Valley.IsValid() && !Target && Hit.GetActor()!=Valley.Get()) return false;
    const auto Edge=[](P Kind){return SurvivalBuild::OnEdge(Kind);};
    const bool Wall=Edge(BuildPiece), Roof=BuildPiece==P::Roof, Floor=SurvivalBuild::Slab(BuildPiece);
    const auto Def=SurvivalBuild::Definition(BuildPiece);
    const FVector Aim=Hit.ImpactPoint;
    constexpr double Grid=SurvivalBuild::Grid, Half=Grid*.5;
    FVector Cell(SurvivalBuild::Snap(Aim.X),SurvivalBuild::Snap(Aim.Y),Aim.Z);
    TArray<ASurvivalBuildActor*> Paid;
    FCollisionQueryParams Terrain=Ray;
    const ASurvivalBuildActor* Tile=nullptr;
    double Best=1.e10;
    for(TActorIterator<ASurvivalBuildActor> It(GetWorld());It;++It){
        if(!It->IsPlayerBuilt()) continue;
        const FVector Loc=It->GetActorLocation();
        if(FVector::DistSquared2D(Loc,Aim)>FMath::Square(560.)) continue;
        Paid.Add(*It);Terrain.AddIgnoredActor(*It);
        if(!SurvivalBuild::Slab(It->GetPiece())) continue;
        const FVector D=Loc-Aim;
        if(FMath::Abs(D.Z)>(Target?260.:45.) || FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))>(Wall || Roof?148.:101.)) continue;
        const double Score=D.SizeSquared2D()+(Target==*It?-100000.:0.);
        if(Score<Best){Best=Score;Tile=*It;}
    }
    const auto Side=[&](FVector Delta){
        if(FMath::Max(FMath::Abs(Delta.X),FMath::Abs(Delta.Y))<8.) return FRotator(0,90.*BuildQuarter,0).RotateVector(FVector::RightVector);
        if(FMath::Abs(Delta.X)>FMath::Abs(Delta.Y)) return FVector(Delta.X<0?-1:1,0,0);
        return FVector(0,Delta.Y<0?-1:1,0);
    };
    bool Supported=false;
    if(Tile && BuildPiece!=P::Field){
        Cell=Tile->GetActorLocation();
        const FVector D=Aim-Cell;
        if(Floor){
            // A central hit on an occupied bay is a duplicate, not a request for another tile.
            if(FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))<42.) return false;
            Cell+=Side(D)*Grid;
        }else{
            Supported=true;
            Cell.Z+=SurvivalBuild::Definition(P::Floor).Height*.5;
            if(Wall){
                const FVector Axis=Side(D);
                Cell+=Axis*Half;
                Rotation=FRotator(0,FMath::Abs(Axis.X)>.5?90.:0.,0).Quaternion();
            }else Rotation=FRotator(0,90.*BuildQuarter,0).Quaternion();
        }
    }
    if(!Supported){
        if(Roof) return false;
        Rotation=FRotator(0,90.*BuildQuarter,0).Quaternion();
        if(Wall){
            if(BuildQuarter%2) Cell.X=SurvivalBuild::Snap(Aim.X-Half)+Half;
            else Cell.Y=SurvivalBuild::Snap(Aim.Y-Half)+Half;
        }
        // Keep all contiguous panels at the same height even on slightly uneven soil.
        double Level=0.;bool Matched=false;
        if(Floor) for(const auto* Other:Paid){
            if(!SurvivalBuild::Slab(Other->GetPiece())) continue;
            const FVector Offset=Other->GetActorLocation()-Cell;
            if(FMath::Abs(Offset.Z)>50 || FMath::Abs(Offset.Size2D()-Grid)>1.) continue;
            const double NewLevel=Other->GetActorLocation().Z-Def.Height*.5;
            if(Matched && FMath::Abs(Level-NewLevel)>1.) return false;
            Matched=true;Level=NewLevel;
        }
        FHitResult Ground;
        if(!GetWorld()->LineTraceSingleByChannel(Ground,Cell+FVector(0,0,65),Cell-FVector(0,0,90),ECC_Visibility,Terrain) ||
           Ground.ImpactNormal.Z<.7 || Cast<ASurvivalHarvestActor>(Ground.GetActor())) return false;
        Cell.Z=Matched?Level:Ground.ImpactPoint.Z+1.;
        for(int32 X:{-1,1}) for(int32 Y:{-1,1}){
            const auto Corner=Cell+Rotation.RotateVector(FVector(X*(Def.Width*.5-4.),Y*(Def.Depth*.5-4.),0));
            FHitResult Under;
            if(!GetWorld()->LineTraceSingleByChannel(Under,Corner+FVector(0,0,20),Corner-FVector(0,0,20),ECC_Visibility,Terrain) ||
               Under.ImpactNormal.Z<.7 || Cast<ASurvivalHarvestActor>(Under.GetActor())) return false;
        }
    }
    if(Roof){
        bool Found=false;
        for(const auto* Other:Paid){
            const auto Kind=Other->GetPiece();
            if(Kind==P::Column && FVector::DistSquared2D(Other->GetActorLocation(),Cell)<1. &&
                FMath::Abs(Other->GetActorLocation().Z-Cell.Z-110.)<1.){Found=true;break;}
            if(!SurvivalBuild::Frame(Kind)) continue;
            const auto D=Other->GetActorLocation()-Cell;
            const double H=SurvivalBuild::Definition(Kind).Height;
            if(FMath::Abs(D.Z-H*.5)<1. && FMath::Abs(D.Size2D()-Half)<1. &&
               FMath::Abs(FVector::DotProduct(D,Other->GetActorForwardVector()))<1.) {Found=true;break;}
        }
        if(!Found) return false;
        Cell.Z+=SurvivalBuild::Definition(P::Wall).Height;
    }
    Extent=FVector(Def.Width,Def.Depth,Def.Height)*.5;
    Center=Cell+FVector(0,0,Extent.Z);
    if(FVector::DistSquared2D(Center,GetActorLocation())>FMath::Square(500.) || FMath::Abs(Center.Z-GetActorLocation().Z)>380.) return false;
    if(Valley.IsValid()){
        const auto D=Center-Valley->ValleyOrigin;
        if(!DzValley::Inside(D.X,D.Y,FMath::Max(Extent.X,Extent.Y))) return false;
    }
    FCollisionQueryParams Check(SCENE_QUERY_STAT(BuildOverlap),false);
    for(const auto* Other:Paid){
        const auto D=Other->GetActorLocation()-Center;
        if(D.SizeSquared2D()<1. && FMath::Abs(D.Z)<1.) return false;
        if(!Wall || !Edge(Other->GetPiece())) continue;
        // Only two perpendicular endpoints may share the volume of a corner post.
        if(FMath::Abs(FVector::DotProduct(Rotation.GetForwardVector(),Other->GetActorForwardVector()))<.01 &&
           FMath::Abs(FMath::Abs(D.X)-Half)<1. && FMath::Abs(FMath::Abs(D.Y)-Half)<1. &&
           FMath::Abs(Other->GetActorLocation().Z-SurvivalBuild::Definition(Other->GetPiece()).Height*.5-Cell.Z)<1.)
            Check.AddIgnoredActor(Other);
    }
    // Measure clearance from the actual oriented footprint rather than the centre of a bay.
    const auto NearPiece=[&](const FVector& Point,double Radius){
        const auto D=Rotation.UnrotateVector(Point-Center);
        const double X=FMath::Max(0.,FMath::Abs(D.X)-Extent.X);
        const double Y=FMath::Max(0.,FMath::Abs(D.Y)-Extent.Y);
        return FMath::Abs(D.Z)<Extent.Z+260. && X*X+Y*Y<Radius*Radius;
    };
    for(TActorIterator<ASurvivalHarvestActor> It(GetWorld());It;++It)
        if(NearPiece(It->GetActorLocation(),It->bRock?55.:42.)) return false;
    for(TActorIterator<ASurvivalMentorActor> It(GetWorld());It;++It)
        if(NearPiece(It->GetActorLocation(),54.)) return false;
    return !GetWorld()->OverlapBlockingTestByChannel(Center,Rotation,ECC_Pawn,FCollisionShape::MakeBox(Extent-FVector(2,2,FMath::Min(2.,Extent.Z*.5))),Check);
}


/** Reuses the exact placement validation for a green/red outline. */
void ASurvivalCharacter::DrawBuildPreview() const
{
    if(BuildPointer() || MenuVisible) return;
    if(Removing){
        if(const auto* A=AimedPiece()){
            const auto D=SurvivalBuild::Definition(A->GetPiece());
            DrawDebugBox(GetWorld(),A->GetActorLocation(),FVector(D.Width,D.Depth,D.Height)*.5+FVector(2),A->GetActorQuat(),FColor(255,87,41),false,0,0,4.f);
        }
        return;
    }
    if(Strip>1 && SurvivalBuild::Slab(BuildPiece)){
        TArray<FVector> Sites; FVector Half; FQuat Turn;
        const bool Ok=PlanStrip(Sites,Half,Turn) && Inventory && Inventory->AllowsConstruction() &&
            SurvivalBuild::Available(Inventory->Model,BuildPiece,BuildFinish)>=Strip;
        if(!Sites.IsEmpty()) for(int I=0;I<Strip;++I){
            const auto Pos=Sites[0]+Turn.GetRightVector()*(SurvivalBuild::Grid*(I==2?-1:I));
            DrawDebugBox(GetWorld(),Pos,Half,Turn,Ok?FColor(91,241,165):FColor(255,98,72),false,0,0,3.f);
        }
        return;
    }
    FVector Center,Extent; FQuat Rotation;
    const bool Valid=FindBuildSite(Center,Extent,Rotation);
    if(Extent.IsNearlyZero()) return;
    if(!Valid && AimedPiece()) return;
    const FColor Ink=Valid && Inventory && Inventory->CanBuild(BuildPiece,BuildFinish)?FColor(91,241,165):FColor(255,98,72);
    const auto Parts=DzStation::Parts(BuildPiece);
    if(Parts.empty()){
        DrawDebugBox(GetWorld(),Center,Extent,Rotation,Ink,false,0,0,2.4f);
        for(int I=-2;I<=2;++I){
            const auto A=Rotation.RotateVector(FVector(Extent.X*I/3.,-Extent.Y,Extent.Z));
            const auto B=Rotation.RotateVector(FVector(Extent.X*I/3.,Extent.Y,Extent.Z));
            DrawDebugLine(GetWorld(),Center+A,Center+B,Ink,false,0,0,1.3f);
            DrawDebugLine(GetWorld(),Center+A,Center+A-FVector(0,0,Extent.Z*2),Ink,false,0,0,1.f);
        }
    }else for(const auto& Part:Parts){
        const auto C=Center+Rotation.RotateVector(FVector(Part.X,Part.Y,Part.Z-Extent.Z));
        DrawDebugBox(GetWorld(),C,FVector(Part.W,Part.D,Part.H)*.5,Rotation,Ink,false,0,0,1.6f);
    }
    const auto Mid=Center+FVector(0,0,Extent.Z+3);
    const auto Arrow=Rotation.GetForwardVector()*FMath::Min(42.,Extent.X*.7);
    DrawDebugDirectionalArrow(GetWorld(),Mid-Arrow,Mid+Arrow,21.f,Ink,false,0,0,2.f);
}


/** Applies collision validation and cost before marking a construction refundable. */
void ASurvivalCharacter::PlaceBuild()
{
    if(ForwardIntent(DzWorld::Intent::Build,static_cast<int32>(BuildPiece),BuildQuarter)) return;
    if(!HasAuthority() || !Inventory || !Vitals || Vitals->GetVitals().Health<=0.f) return;
    FVector Center=FVector::ZeroVector,Extent=FVector::ZeroVector; FQuat Rotation=FQuat::Identity;
    if(Strip>1 && SurvivalBuild::Slab(BuildPiece) && GetNetMode()==NM_Standalone){PlaceStrip();return;}
    if(!FindBuildSite(Center,Extent,Rotation)) {Inventory->SetNotice(TEXT("Brak miejsca lub podpory. Wskaż wolny brzeg podłogi."));return;}
    if(!Inventory->AllowsConstruction()) {Inventory->SetNotice(TEXT("Learn construction through the story; J journal"));return;}
    if(!Inventory->CanBuild(BuildPiece,BuildFinish)) {Inventory->SetNotice(TEXT("Za mało materiałów."));return;}
    FActorSpawnParameters Params; Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Built=GetWorld()->SpawnActor<ASurvivalBuildActor>(ASurvivalBuildActor::StaticClass(),Center,Rotation.Rotator(),Params);
    if(!IsValid(Built)) return;
    Built->SetPiece(BuildPiece,BuildFinish);
    const auto Before=Inventory->GetStory().GetStage();
    if(!Inventory->SpendBuild(BuildPiece,BuildFinish)) {Built->Destroy();return;}
    Built->MarkPaid();
    if(Inventory->GetStory().GetStage()==Before) Inventory->SetNotice(TEXT("Element postawiony"));
}

/** Shared support check for every destructive action. */
bool ASurvivalCharacter::CarriesLoad(const ASurvivalBuildActor* Built) const
{
    // Keep supported modules in place until the player has removed the load.
    using P=SurvivalBuild::Piece;
    const auto Kind=Built->GetPiece();
    const double Top=Built->GetActorLocation().Z+SurvivalBuild::Definition(Kind).Height*.5;
    for(TActorIterator<ASurvivalBuildActor> It(GetWorld());It;++It){
        if(!It->IsPlayerBuilt() || *It==Built) continue;
        const double Bottom=It->GetActorLocation().Z-SurvivalBuild::Definition(It->GetPiece()).Height*.5;
        if(FMath::Abs(Top-Bottom)>1.) continue;
        const auto D=It->GetActorLocation()-Built->GetActorLocation();
        const bool OnTile=SurvivalBuild::Slab(Kind) && FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))<=101.;
        const bool OnWall=It->GetPiece()==P::Roof && (FMath::Abs(D.Size2D()-100.)<1. || (Kind==P::Column && D.Size2D()<1.));
        if(OnTile || OnWall) return true;
    }
    return false;
}

/** Target only a paid component within 2.5 m, through the same view as the swing. */
ASurvivalBuildActor* ASurvivalCharacter::SwingPiece(FHitResult* Out) const
{
    if(!GetWorld() || !FollowCamera || GetNetMode()!=NM_Standalone || bBuildMode || RidingDemo || bClimbing) return nullptr;
    FHitResult Hit;
    const auto Start=FollowCamera->GetComponentLocation();
    const auto End=Start+FollowCamera->GetForwardVector()*(FVector::Dist(Start,GetActorLocation())+250.);
    if(!GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(StructureHit),false,this)) ||
       FVector::DistSquared(Hit.ImpactPoint,GetActorLocation())>250.*250.) return nullptr;
    auto* Part=Cast<ASurvivalBuildActor>(Hit.GetActor());
    if(!IsValid(Part) || !Part->IsPlayerBuilt()) return nullptr;
    if(Out) *Out=Hit;
    return Part;
}

/** Repairs consume the core material of the target, independent of catalogue selection. */
void ASurvivalCharacter::RepairTarget()
{
    if(GetNetMode()!=NM_Standalone || !bBuildMode || MenuVisible || bInventoryOpen || BuildPointer() ||
        !Inventory || !Vitals || Vitals->GetVitals().Health<=0.f) return;
    auto* Part=AimedPiece();
    if(!Part){Inventory->SetNotice(TEXT("Wskaż swoją konstrukcję."));return;}
    if(!Part->Wear){Inventory->SetNotice(TEXT("Ten element jest w pełni sprawny."));return;}
    const auto Kind=Part->GetPiece();
    const int Finish=Part->Surface();
    if(!SurvivalBuild::Repair(Inventory->Model,Kind,Finish,Part->Wear)){
        Inventory->SetNotice(TEXT("Brakuje surowca do naprawy."));return;
    }
    const int Limit=SurvivalBuild::Strength(Kind,Finish);
    Inventory->SetNotice(FString::Printf(TEXT("Naprawiono   %d / %d"),Limit-Part->Wear,Limit));
}

/** Only player-paid pieces are eligible; reject full inventory before destroying. */
void ASurvivalCharacter::DemolishBuild()
{
    if(!bBuildMode || BuildPointer()) return;
    if(ForwardIntent(DzWorld::Intent::Demolish)) return;
    if(!bBuildMode || bInventoryOpen || !HasAuthority() || !Inventory || !Vitals || Vitals->GetVitals().Health<=0.f) return;
    auto* Built=AimedPiece();
    if(!Built) return;
    if(CarriesLoad(Built)){Inventory->SetNotice(TEXT("Najpierw rozbierz element oparty na tej podporze."));return;}
    // Actor destruction in the game thread prevents a second interaction with this piece.
    if(!Inventory->RefundBuild(Built->GetPiece(),Built->Surface(),Built->Wear)) {Inventory->SetNotice(TEXT("Plecak pełny. Konstrukcja pozostaje."));return;}
    Built->MarkRefunded();
    Built->SetActorEnableCollision(false);
    Built->Destroy();
    Inventory->SetNotice(TEXT("Rozebrano. Odzysk zależy od stanu elementu."));
}


/** Native capsule crouch requests collision-safe height change and stops sprint. */
void ASurvivalCharacter::StartCrouch()
{
    if(bClimbing || bInventoryOpen) return;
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
    if((!bInventoryOpen && !BattleLive) || !IsLocallyControlled() || !GetWorld() || !Inventory) return;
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
    if(MenuVisible) return;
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
    FlushLanHero();
    if(bStylePaused) UGameplayStatics::SetGamePaused(this,false);
    EndPlayerFall();
    SetForestView(false);
    ClearWildlife();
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
    if(auto* Part=Cast<ASurvivalBuildActor>(StrokeTarget.Get())){
        if(SwingPiece(&Hit)!=Part) return;
        const auto Kind=Part->GetPiece();
        const int Finish=Part->Surface(),Limit=SurvivalBuild::Strength(Kind,Finish);
        const bool Axe=StrokeState.Current==SurvivalHarvest::Tool::Axe;
        const int After=SurvivalBuild::Strike(Kind,Finish,Part->Wear,Axe,false);
        const bool Blocked=After==Limit && CarriesLoad(Part);
        Part->Wear=Blocked?Limit-1:After;
        EmitChips(Hit,SurvivalBuild::Impact(Kind,Finish,false)==40);
        if(Part->Wear==Limit){
            Part->MarkRefunded();Part->SetActorEnableCollision(false);Part->Destroy();
            Inventory->SetNotice(TEXT("Zniszczono element. Surowce przepadły."));
        }else Inventory->SetNotice(Blocked?FString(TEXT("Podpora pod obciążeniem. Najpierw usuń oparty element.")):
            FString::Printf(TEXT("Wytrzymałość   %d / %d     B + H   Napraw"),Limit-Part->Wear,Limit));
        return;
    }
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

/** Fit each sleeve to its own wrist, including the mirrored left guard. */
void ASurvivalCharacter::TrackWrist()
{
    auto Fit=[this](UStaticMeshComponent* Hand,UStaticMeshComponent* Sleeve,double Side){
        if(!Hand->IsVisible() || !Sleeve->GetStaticMesh())return;
        const FVector Joint=Hand->GetRelativeLocation()+Hand->GetRelativeRotation().RotateVector(FVector(-8,4*Side,-3));
        const FVector Wrist=ToolRoot->GetRelativeTransform().TransformPosition(Joint);
        const FVector Delta=FVector(20,53*Side,-65)-Wrist;
        const auto Bounds=Sleeve->GetStaticMesh()->GetBounds();
        const double Unit=20.5/FMath::Max(double(Bounds.BoxExtent.Z),.001);
        const FVector Axis=Bounds.Origin.Z<0.?-FVector::UpVector:FVector::UpVector;
        const FQuat Aim=FQuat::FindBetweenNormals(Axis,Delta.GetSafeNormal());
        Sleeve->SetRelativeTransform(FTransform(Aim,Wrist,FVector(Unit,Unit,Unit*Delta.Size()/40.)));
    };
    Fit(GripHand.Get(),GripSleeve.Get(),1.);
    Fit(LeftFist.Get(),LeftSleeve.Get(),-1.);
}

/** Validate the original target every frame. Releasing stops repeats but lets a committed blow finish. */
void ASurvivalCharacter::ContinueGathering()
{
    auto* Node=Cast<ASurvivalHarvestActor>(HeldNode.Get());
    if(!Node) return;
    const auto* PC=Cast<APlayerController>(Controller);
    if(FieldCaptured || SheetVisible() || !PC || !PC->IsInputKeyDown(EKeys::LeftMouseButton) || bInventoryOpen || bBuildMode ||
       !Vitals || Vitals->GetVitals().Health<=0.f || !Node->CanContinue(ActiveHarvestTool()) ||
       FindInteractionTarget()!=Node) {
        HeldNode.Reset();
        return;
    }
    if(StrokeState.Current==SurvivalHarvest::Tool::Hands) SwingTool();
}

SurvivalAvatar::RacialTraits ASurvivalCharacter::ActiveTraits() const
{
    if(!GetWorld() || GetNetMode()!=NM_Standalone || !bStyleStarted || bStartingStyle)return {};
    return RacePower.at(GetWorld()->GetTimeSeconds());
}

void ASurvivalCharacter::ActivateRacePower()
{
    if(GetNetMode()!=NM_Standalone || !bStyleStarted || bStartingStyle || bInventoryOpen || StyleRow>=0 ||
       MenuVisible || HeroSheetOpen || bBuildMode || bClimbing || RidingDemo || PlayerFall.active ||
       DefeatView>0 || !Vitals || !Inventory || Vitals->Vitals.Health<=0.f)return;
    const double Now=GetWorld()->GetTimeSeconds();
    if(!RacePower.trigger(Now,Vitals->Vitals.Health)){
        Inventory->SetNotice(Now<RacePower.ready?
            FString::Printf(TEXT("Odnowienie za %d s"),FMath::CeilToInt(float(RacePower.ready-Now))):
            FString(TEXT("Masz pełne zdrowie")));
        return;
    }
    const auto Effect=RacePower.at(Now);
    Vitals->Vitals.Health=FMath::Min(100.f,Vitals->Vitals.Health+Effect.healing);
    Vitals->Vitals.Stamina=FMath::Min(100.f,Vitals->Vitals.Stamina+Effect.energy);
    Vitals->OnVitalsUpdated.Broadcast();
}

FVector ASurvivalCharacter::GetPawnViewLocation() const
{
    return Super::GetPawnViewLocation()+FVector(0,0,BaseEyeHeight*(GetActorScale3D().Z-1.));
}

// Native crouch/uncrouch restores the class default unscaled capsule. Keep
// that shape intact and scale the root uniformly so both stances stay fitted.
bool ASurvivalCharacter::CommitRace()
{
    if(GetNetMode()!=NM_Standalone)return true;
    auto* Capsule=GetCapsuleComponent();
    const float Half=.5f*Appearance.Cm();
    const float Scale=Half/Capsule->GetUnscaledCapsuleHalfHeight();
    const float Current=Capsule->GetScaledCapsuleHalfHeight();
    const FVector Centre=GetActorLocation()+FVector(0,0,Half-Current);
    const auto Blocked=[&](const TCHAR* Message){
        if(Inventory)Inventory->SetNotice(Message);
        return false;
    };
    if(bIsCrouched || bCrouchHeld || RidingDemo || bClimbing)
        return Blocked(TEXT("Wstań i zejdź z wierzchowca przed zmianą postaci"));
    if(Half>Current && GetWorld()->OverlapBlockingTestByChannel(Centre,FQuat::Identity,
        Capsule->GetCollisionObjectType(),FCollisionShape::MakeCapsule(Capsule->GetUnscaledCapsuleRadius()*Scale,Half),
        FCollisionQueryParams(SCENE_QUERY_STAT(RaceClearance),false,this),
        FCollisionResponseParams(Capsule->GetCollisionResponseToChannels())))
        return Blocked(TEXT("Brak miejsca na taki wzrost. Wybierz niższą postać."));
    if(!FMath::IsNearlyEqual(Half,Current)){
        const FTransform Target(GetActorQuat(),Centre,FVector(Scale));
        if(!SetActorTransform(Target,false,nullptr,ETeleportType::TeleportPhysics))
            return Blocked(TEXT("Nie można zmienić wzrostu w tym miejscu"));
    }
    RacePower.select(Appearance.Kind());
    return true;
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
    if(bClimbing || bStartingStyle) return;
    if(!Inventory || !Vitals || Vitals->GetVitals().Health<=0.f) return;
    if(StyleRow<0) {
        if(!bInventoryOpen) ToggleInventory();
        bCompareStyle=false;PreviousStyle=Appearance;StyleRow=0;StyleHistory.begin(Appearance);
    } else {
        if(!CommitRace())return;
        if(!FParse::Param(FCommandLine::Get(),TEXT("DZCheck")) && !FParse::Param(FCommandLine::Get(),TEXT("DZValleyBattle"))) StyleConfig(true);
        StyleRow=-1;bPortrait=false;
        Inventory->SetNotice(TEXT("Zapisano wygląd postaci"));
    }
    RefreshPreview();
}

/** Toggle face framing only while the creator owns the preview. */
void ASurvivalCharacter::TogglePortrait()
{
    if(MenuVisible) return;
    if(StyleRow>=0) {bPortrait=!bPortrait;RefreshPreview();}
}

/** Arrow navigation and mouse actions share the same bounded selector. */
void ASurvivalCharacter::EditStyle(int32 RowDelta,int32 ValueDelta)
{
    const int32 Field=SurvivalAvatar::MoveField(StyleRow,RowDelta);
    ChooseStyle(Field,ValueDelta?SurvivalAvatar::Step(Field,Appearance.Value[Field],ValueDelta):-1);
}

void ASurvivalCharacter::ChooseStyle(int32 Field,int32 Choice)
{
    namespace A=SurvivalAvatar;
    if(StyleRow<0 || Field<0)return;
    if(Field>=A::Count+12 && Field<=A::Count+14){
        constexpr double Angles[]={0.,42.,90.};
        if(IsValid(Preview))Preview->SetReviewAngle(Angles[Field-A::Count-12]);
        return;
    }
    if(Field==A::Count+10){bCompareStyle=!bCompareStyle;RefreshPreview();return;}
    if(Field!=A::Count+5 && Field!=A::Count+6)bCompareStyle=false;
    if(Field<A::Count){
        if(A::Page(Field)!=A::Page(StyleRow) || (A::Page(Field)==3 && Field!=StyleRow))
            bPortrait=A::PortraitField(Field);
        StyleRow=Field;
        if(Choice==-2 || Choice==-3)Choice=A::Step(Field,Appearance.Value[Field],Choice==-2?-1:1);
        if(Choice<0){RefreshPreview();return;}
        Appearance.Set(Field,Choice);
    }else{
        switch(Field-A::Count){
        case 0:StyleHistory.restore(Appearance,-1);RefreshPreview();return;
        case 1:StyleHistory.restore(Appearance,1);RefreshPreview();return;
        case 2:case 15:
            for(int32 I=1;I<A::Count;++I){
                if(I==A::Race)continue;
                if(Field==A::Count+15 && A::Page(I)!=A::Page(StyleRow))continue;
                const int32 N=A::Options[I];
                Appearance.Set(I,A::Slider(I)?(FMath::RandRange(0,N-1)+FMath::RandRange(0,N-1))/2:FMath::RandRange(0,N-1));
            }
            break;
        case 3:Appearance=PreviousStyle;break;
        case 4:if(bStartingStyle)EnterWorld();else ToggleStyle();return;
        case 5:TogglePortrait();return;
        case 6:RotatePreview();return;
        case 7:case 8:case 9:A::facePreset(Appearance,Field-A::Count-7);break;
        case 11:Appearance.Set(StyleRow,PreviousStyle.Value[StyleRow]);break;
        default:return;
        }
    }
    StyleHistory.record(Appearance);
    RefreshPreview();
}



/** Restrict approach detection to the small, explicitly authored landing zone. */
ASurvivalMineLadder* ASurvivalCharacter::NearbyLadder() const
{
    if(!GetWorld()||GetNetMode()!=NM_Standalone||bClimbing||bInventoryOpen||bStartingStyle||bBuildMode||bCrouchHeld||StrokeState.Pending)return nullptr;
    for(TActorIterator<ASurvivalMineLadder> It(GetWorld());It;++It)
        if(It->CanMount(*this))return *It;
    return nullptr;
}

/** Mount or exit only when the ladder accepts a collision-checked action. */
bool ASurvivalCharacter::InteractLadder()
{
    if(bClimbing){
        if(MineLadder.IsValid()&&MineLadder->TryExit(*this,LadderState)){
            bClimbing=false;MineLadder.Reset();LadderAxis=0;StopClimbVisual();
            Inventory->SetNotice(TEXT("Ladder: returned to landing"));
        }else Inventory->SetNotice(TEXT("Reach a landing and clear the exit first"));
        return true;
    }
    auto* Ladder=NearbyLadder();
    if(!Ladder)return false;
    if(Ladder->TryMount(*this,LadderState)){
        bClimbing=true;MineLadder=Ladder;LadderAxis=0;bSprintHeld=false;HeldNode.Reset();
        StartClimbVisual();
        Inventory->SetNotice(TEXT("W/S to climb; release at landing; E to exit"));
    }else Inventory->SetNotice(TEXT("Ladder entry blocked"));
    return true;
}

/** Preserve collision rather than moving through a missing anchor or dead pawn. */
void ASurvivalCharacter::TickLadder(float Seconds)
{
    if(!MineLadder.IsValid()||!Vitals||Vitals->GetVitals().Health<=0.f||
       !MineLadder->Step(*this,LadderState,LadderAxis,Seconds)){
        bClimbing=false;MineLadder.Reset();LadderAxis=0;StopClimbVisual();
        GetCharacterMovement()->StopMovementImmediately();
        GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    }
}

/** Checkpoints do not persist a transient climb state. */
void ASurvivalCharacter::SaveOutsideLadder()
{
    if(FParse::Param(FCommandLine::Get(),TEXT("DuelArena"))) return;
    if(DzMineExplore::IsTestWorld(GetWorld())){if(Inventory)Inventory->SetNotice(TEXT("Session test: save disabled"));return;}
    if(bClimbing){if(Inventory)Inventory->SetNotice(TEXT("Exit the ladder before saving"));return;}
    SaveWorld();
}

/** Prevent loading persistent saves inside the disposable secret test map. */
void ASurvivalCharacter::LoadOutsideMine()
{
    if(FParse::Param(FCommandLine::Get(),TEXT("DuelArena"))) return;
    if(MenuVisible) return;
    if(DzMineExplore::IsTestWorld(GetWorld())){if(Inventory)Inventory->SetNotice(TEXT("Session test: load disabled"));return;}
    LoadWorld();
}

/** Prevent importing legacy persistent saves in the session test map. */
void ASurvivalCharacter::ImportOutsideMine()
{
    if(FParse::Param(FCommandLine::Get(),TEXT("DuelArena"))) return;
    if(MenuVisible) return;
    if(DzMineExplore::IsTestWorld(GetWorld())){if(Inventory)Inventory->SetNotice(TEXT("Session test: import disabled"));return;}
    ImportLegacy();
}

/** Load a verified local pair. Neither an absent asset nor a mismatch changes the base character. */
void ASurvivalCharacter::StartClimbVisual()
{
    if(!ClimbVisual||bClimbVisualActive||!IsLocallyControlled())return;
    const FString Sex=Appearance.Value[SurvivalAvatar::Body]?TEXT("Male"):TEXT("Female");
    const FString Folder=TEXT("/Game/SurvivalArt/R11Motion/")+Sex+TEXT("/");
    auto* Body=LoadObject<USkeletalMesh>(nullptr,*(Folder+TEXT("SK_")+Sex+TEXT(".SK_")+Sex),nullptr,LOAD_NoWarn);
    auto* Clip=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("A_climb.A_climb")),nullptr,LOAD_NoWarn);
    if(!Body||!Clip||!Body->GetSkeleton()||Body->GetSkeleton()!=Clip->GetSkeleton()||
       FMath::Abs(Clip->GetPlayLength()-1.f)>.08f){
        UE_LOG(LogTemp,Warning,TEXT("R11 climb motion: optional asset unavailable or mismatched"));return;
    }
    ClimbVisual->SetSkeletalMeshAsset(Body);
    ClimbVisual->SetRelativeLocation(FVector(0,0,-GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
    ClimbVisual->SetRelativeScale3D(FVector::OneVector);
    ClimbVisual->SetComponentTickEnabled(true);ClimbVisual->SetVisibility(true);
    ClimbVisual->PlayAnimation(Clip,true);ClimbVisual->SetPlayRate(0.f);
    bClimbPriorMeshVisible=GetMesh()->IsVisible();GetMesh()->SetVisibility(false);
    bClimbVisualActive=true;UpdateClimbVisual();
}

/** Use actual swept distance for pose; movement blocked or stopped means frozen limbs. */
void ASurvivalCharacter::UpdateClimbVisual()
{
    if(!bClimbVisualActive)return;
    if(!bClimbing){StopClimbVisual();return;}
    ClimbVisual->SetPosition(static_cast<float>(DzMineMotion::ClimbPhase(LadderState.Pos)),false);
}

/** Restore the previous visible state and stop component ticking. */
void ASurvivalCharacter::StopClimbVisual()
{
    if(!bClimbVisualActive)return;
    ClimbVisual->Stop();ClimbVisual->SetVisibility(false);ClimbVisual->SetComponentTickEnabled(false);
    GetMesh()->SetVisibility(bClimbPriorMeshVisible);bClimbVisualActive=false;
}

#include "SurvivalLegIK.h"
#include "SurvivalClimateDirector.h"
#include "Components/CapsuleComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"

/** Use the same cell as the HUD. A stationary mouse must not steal arrow-key focus. */
void ASurvivalCharacter::NavigateMap()
{
    const auto* PC=Cast<APlayerController>(Controller);
    if(!PC || !Valley.IsValid() || !Vitals || Vitals->GetVitals().Health<=0.f)return;
    float X=-1,Y=-1;
    int Hover=-1;
    if(PointerXY(X,Y)){
        MapChoice.Pointer(X,Y);
        int32 W=0,H=0;
        PC->GetViewportSize(W,H);
        Hover=DzFieldUI::Mouse{X,Y,float(W),float(H)}.Map();
    }
    const auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    const int Dx=int(Press(EKeys::Right))-int(Press(EKeys::Left));
    const int Dy=int(Press(EKeys::Down))-int(Press(EKeys::Up));
    if(Dx || Dy){
        const auto Here=GetActorLocation()-Valley->ValleyOrigin;
        MapChoice.Step(Hover,DzFieldUI::MapSelection::World(Here.X,Here.Y),Dx,Dy);
    }
    if(Press(EKeys::Delete))MapChoice.Pin=-1;
    else if(Press(EKeys::Enter) && !PC->IsInputKeyDown(EKeys::LeftAlt) && !PC->IsInputKeyDown(EKeys::RightAlt))
        MapChoice.Toggle(MapChoice.Preview(Hover));
}

/** Local showcase controls and two-link procedural limbs, in centimetres. */
void ASurvivalCharacter::DemoTick(float Dt)
{
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC) return;
    const bool Free=!bInventoryOpen && !bJournalOpen && !bTownPanel && !HeroSheetOpen;
    const auto Key=[&](FKey K){return Free && PC->WasInputKeyJustPressed(K);};
    if(Key(EKeys::O)) for(TActorIterator<ASurvivalClimateDirector> It(GetWorld());It;++It){
        It->DemoWeather=(It->DemoWeather+1)%5;
        Inventory->SetNotice(FString::Printf(TEXT("Weather: %s"),*It->GetClimate().Weather.ToString()));
    }
    if(!IsValid(Inventory.Get())) return;
    if(bBuildMode || !Free || MenuVisible) Atlas=false;
    if(Valley.IsValid() && Free && !MenuVisible && !bBuildMode){
        if(Key(EKeys::M)){Atlas=!Atlas;FieldInput();}
        if(Key(EKeys::N)) Survey=(Survey+1)%6;
        if(Atlas && Key(EKeys::F)){
            Workshop=!Workshop;WorkshopNote.Reset();
            if(Workshop){
                const auto Place=GetActorLocation()-Valley->ValleyOrigin;
                RecipeRank=DzHabitat::Rank(DzHabitat::Nearest(Place.X,Place.Y));RecipeChoice=0;ArmourTab=0;
            }
        }
        if(Atlas && Workshop)WorkshopInput();
        else if(Atlas)NavigateMap();
        if(!Atlas && Key(EKeys::U)) GatherLocal();
    }
    if(bBuildMode && Free){
        if(Key(EKeys::Y) && !BuildPointer() && SurvivalBuild::Slab(BuildPiece)) Strip=Strip%3+1;
        if(Key(EKeys::H)) RepairTarget();
        if(Key(EKeys::F)) OpenPlans(!BuildPointer());
        if(BuildPointer()){
            float MX=0,MY=0;
            if(PointerXY(MX,MY) && !PlanPointer.Equals(FVector2D(MX,MY),.5)){
                PlanKeyboard=false;PlanPointer=FVector2D(MX,MY);
                const int32 Hover=PanelHit(false);
                if(Hover>=0 && Hover<int32(SurvivalBuild::Piece::Count)) FocusRecipe=Hover;
            }
        }
        if(Key(EKeys::Q)){BuildFinish=(BuildFinish+1)%SurvivalBuild::Finishes;PlanKeyboard=true;}
        if(Key(EKeys::Down)) ShiftPlan(1);
        if(Key(EKeys::Up)) ShiftPlan(-1);
        if(BuildPointer()){
            if(Key(EKeys::Right)) ShiftPage(1);
            if(Key(EKeys::Left)) ShiftPage(-1);
        }else if(Key(EKeys::MiddleMouseButton)){
            if(auto* Source=AimedPiece()){BuildFinish=Source->Surface();ChoosePlan(int32(Source->GetPiece()));}
            else Inventory->SetNotice(TEXT("Wskaż postawiony element, aby wybrać jego projekt."));
        }
    }
    if(!Valley.IsValid() && (bBuildMode || Key(EKeys::L)) && !DemoGrant){
        DemoGrant=true;
        Inventory->AddItem(ESurvivalItem::Wood,6);
        Inventory->AddItem(ESurvivalItem::Stone,4);
        Inventory->AddItem(ESurvivalItem::Bark,2);
        Inventory->AddItem(ESurvivalItem::Clay,4);
        Inventory->AddItem(ESurvivalItem::Gold,2);
        Inventory->AddItem(ESurvivalItem::CopperOre,2);
        Inventory->AddItem(ESurvivalItem::IronOre,2);
        Inventory->SetNotice(TEXT("Zestaw budowniczego   /   F  Katalog     Q  Materiał     L  Uzupełnij"));
    }else if(!Valley.IsValid() && Key(EKeys::L)){
        const auto Kind=BuildPointer()?static_cast<SurvivalBuild::Piece>(FocusRecipe):BuildPiece;
        for(int32 I=0;I<3;++I){
            const auto Cost=SurvivalBuild::Price(Kind,BuildFinish,I);
            const auto Item=static_cast<ESurvivalItem>(Cost.Material);
            if(Cost.Amount && Cost.Amount>Inventory->CountItem(Item))
                Inventory->AddItem(Item,Cost.Amount-Inventory->CountItem(Item));
        }
        Inventory->SetNotice(Inventory->CanBuild(Kind,BuildFinish)?TEXT("Masz materiały na wybrany projekt."):TEXT("Zwolnij miejsce w plecaku i ponów L."));
    }
    if(!bBuildMode && Key(EKeys::F8) && !bIsCrouched && GetCharacterMovement()->IsMovingOnGround()){
        RidingDemo=!RidingDemo; if(RidingDemo) TargetCameraDistance=525.f;
        Inventory->SetNotice(RidingDemo?TEXT("Horse | Shift gallop | F8 dismount"):TEXT("On foot"));
    }
    if(!bBuildMode && Key(EKeys::F10)){
        const bool Shift=PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::RightShift);
        if(Shift){SideView=!SideView || !WalkDemo;WalkDemo=true;}
        else{WalkDemo=!WalkDemo;SideView=false;}
    }
    if(bIsCrouched || bBuildMode) RidingDemo=false;
    const bool Ride=RidingDemo;
    FName Sky;
    for(TActorIterator<ASurvivalClimateDirector> It(GetWorld());It;++It){Sky=It->GetClimate().Weather;break;}
    if(MotionFrame>0 && GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("DZHarnessQA"))){
        const int32 ReviewSet=(MotionFrame-15)/120;
        Sky=FParse::Param(FCommandLine::Get(),TEXT("DZBiomeKits"))?TEXT("wind"):ReviewSet==0?TEXT("wind"):ReviewSet==1?TEXT("rain"):TEXT("snow");
    }
    const double Breeze=Sky==TEXT("wind")?1.:Sky==TEXT("rain")?.62:Sky==TEXT("snow")?.48:.12;
    HarnessWind+=(Breeze-HarnessWind)*(1.-FMath::Exp(-3.*Dt));
    const bool Snowing=Sky==TEXT("snow"), Raining=Sky==TEXT("rain");
    DemoSnow=FMath::Clamp(DemoSnow+Dt*(Snowing?.16:Raining?-.34:-.18),0.,1.);
    DemoWet=FMath::Clamp(DemoWet+Dt*(Raining?.28:-.12),0.,1.);
    if(!Ride && RiderMesh) RiderMesh->SetVisibility(false);
    const bool External=Ride || OutsideView();
    ToolRoot->SetHiddenInGame(External,true);
    RegionalShield->SetHiddenInGame(External);
    for(auto* Component:{GripSleeve.Get(),LeftSleeve.Get(),OffhandShield.Get()})
        Component->SetHiddenInGame(External);
    if(!External){
        HideFigure();
        for(auto& Part:DemoParts)Part->SetVisibility(false);
        return;
    }
    if(Ride){
        HideFigure();
        for(auto& Part:DemoParts) Part->SetVisibility(false);
        GetCharacterMovement()->MaxWalkSpeed=(bSprintHeld && Vitals && Vitals->CanSprint())?820.f:310.f;
        if(!AnimateRider(Dt,GetVelocity().Size2D())){
            RidingDemo=false;Inventory->SetNotice(TEXT("Missing Content/DZRide.bin"));
        }
        return;
    }
    if(PoseFigure(Dt)){
        for(auto& Part:DemoParts)Part->SetVisibility(false);
        return;
    }
    const double Speed=GetVelocity().Size2D();
    DemoPhase=SurvivalLegIK::Advance(DemoPhase,GetCharacterMovement()->IsMovingOnGround()?Speed*Dt:0,Ride?44.:26.);
    int32 Index=0;
    const FTransform Base(FRotator(0,GetActorRotation().Yaw,0),GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
    // Stable slots keep meshes and materials allocated across gait changes.
    auto Ball=[&](FVector Pos,FVector Size,const TCHAR* Mat,FQuat Rot=FQuat::Identity){
        if(!DemoParts.IsValidIndex(Index)){
            auto* M=NewObject<UStaticMeshComponent>(this);
            M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")));
            M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCanEverAffectNavigation(false);
            M->SetupAttachment(GetRootComponent());M->RegisterComponent();
            SurvivalArt::Apply(*M,Mat);DemoParts.Add(M);
        }
        auto* M=DemoParts[Index++].Get();M->SetVisibility(true);
        M->SetWorldTransform(FTransform(Base.GetRotation()*Rot,Base.TransformPosition(Pos),Size*.01));
    };
    auto Bone=[&](FVector A,FVector B,double D,const TCHAR* Mat){
        Ball((A+B)*.5,FVector(D,D,(A-B).Size()+D*.42),Mat,FRotationMatrix::MakeFromZ(B-A).ToQuat());
    };
    auto Limb=[&](FVector A,FVector B,double L,double Sign,double Width,const TCHAR* Mat){
        auto S=SurvivalLegIK::Solve(L,L,(B-A).Size());
        FVector Axis=(B-A).GetSafeNormal();
        FVector K=A+Axis*S.Along+FVector(-Axis.Z,0,Axis.X)*S.Bend*Sign;
        Bone(A,K,Width,Mat);Bone(K,A+Axis*S.Reach,Width*.85,Mat);
    };
    const TCHAR* Hide=TEXT("Hide"),*Dark=TEXT("Leather"),*Coat=TEXT("Cloth"),*Black=TEXT("Flint");
    double Bob=FMath::Sin(12.56637*DemoPhase)*FMath::Min(1.,Speed/180.);
    const double Bend=Evasion.remaining>0?FMath::Sin(PI*Evasion.phase()):0.;
    const double Tuck=Evasion.roll?FMath::Min(1.,Bend*1.6):0.;
    double H=(Ride?145+3*Bob:(bIsCrouched?56:86)+Bob)-18*Bend-9*Tuck;
    Ball({0,0,H+29},{38,47,65},Coat);
    Ball({0,0,H+10},{41,49,10},Dark);
    Ball({0,0,H+59},{19,19,21},Hide); Ball({2,0,H+72},{26,24,30},Hide);
    Ball({0,0,H+80},{30,28,21},Dark);
    Ball({-19,0,H+34},{18,35,42},Dark);
    const bool WearingQuiver=BackQuiver->IsVisible() || BowCase->IsVisible();
    if(BowCase->IsVisible())BowCase->SetWorldTransform(FTransform(Base.GetRotation()*FRotator(0,0,24).Quaternion()*FRotator(0,180,0).Quaternion(),Base.TransformPosition(FVector(-26,-4,H+28)),FVector(.85)));
    DemoParts[Index-1]->SetVisibility(!WearingQuiver);
    if(WearingQuiver) BackQuiver->SetWorldTransform(FTransform(Base.GetRotation()*FRotator(0,0,24).Quaternion()*FRotator(0,90,0).Quaternion(),Base.TransformPosition(FVector(-25,-4,H+31)),FVector(1)));
    for(int Side:{-1,1}){
        double Y=Side*11.;
        auto Step=SurvivalLegIK::Sample(DemoPhase,Side>0,26.,16.);
        double F=FMath::Min(1.,Speed/140.);
        FVector Foot(Ride?7:Step.Offset*F,Ride?Side*37.:Y,Ride?H-57:6+Step.Lift*F);
        Foot+=FVector(24*Tuck,Side*12*Bend,38*Tuck);
        Limb({0,Y,H},Foot,43,1,16,Dark);
        Ball(Foot+FVector(6,0,0),{28,15,13},Black);
        FVector Hand(Ride?44:-Step.Offset*F,Y*2.2,H+(Ride?20:-3));
        Hand=FMath::Lerp(Hand,FVector(32,Y*1.6,H+29),Tuck);
        FVector Elbow(-6-Hand.X*.18,Y*2.45,H+21);
        Bone({0,Y*2,H+49},Elbow,14,Coat);Bone(Elbow,Hand,12,Dark);
        Ball(Hand,{12,11,14},Hide);
    }
    const double Cover=DemoSnow*DemoSnow*(3.-2.*DemoSnow);
    auto Layer=[&](FVector Pos,FVector Size){
        Ball(Pos,Size*FMath::Max(.01,Cover),TEXT("Snow"));
        DemoParts[Index-1]->SetVisibility(Cover>.02);
    };
    Layer({0,0,H+89},{26,24,5});
    Layer({-19,0,H+54},{17,31,5});
    if(WearingQuiver) DemoParts[Index-1]->SetVisibility(false);
    for(int Side:{-1,1}) Layer({0,Side*19.,H+54},{17,15,5});
    const FName WetTag(TEXT("WetDemo"));
    if(DemoParts[0]->ComponentTags.Contains(WetTag)!=(DemoWet>.5)){
        if(DemoWet>.5) DemoParts[0]->ComponentTags.AddUnique(WetTag);
        else DemoParts[0]->ComponentTags.Remove(WetTag);
        SurvivalArt::Apply(*DemoParts[0],DemoWet>.5?Dark:Coat);
    }
    while(Index<DemoParts.Num()) DemoParts[Index++]->SetVisibility(false);
    if(Evasion.remaining>0)PoseEvasion(Base);
}

/** Keep the lowest visible part on the floor throughout the rotation. */
void ASurvivalCharacter::PoseEvasion(const FTransform& Base)
{
    const double Phase=Evasion.phase();
    const double Angle=Evasion.roll?2.*PI*FMath::Clamp((Phase-.12)/.76,0.,1.):.28*FMath::Sin(PI*Phase);
    const FQuat Tilt(FVector::CrossProduct(FVector::UpVector,EvadeDirection),Angle);
    const FVector Pivot=Base.GetLocation()+FVector(0,0,80);
    double Floor=1.e9;
    for(auto& Part:DemoParts)if(Part->IsVisible()){
        const FVector Pos=Pivot+Tilt.RotateVector(Part->GetComponentLocation()-Pivot);
        Part->SetWorldLocationAndRotation(Pos,Tilt*Part->GetComponentQuat());
        Floor=FMath::Min(Floor,Pos.Z-Part->Bounds.BoxExtent.Z);
    }
    for(auto& Part:DemoParts)if(Part->IsVisible())
        Part->AddWorldOffset(FVector(0,0,Base.GetLocation().Z-Floor));
}




#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

/** Read the baked R1 and Quaternius vertex samples once. Reject incomplete or incompatible data. */
struct FDZRiderFrames
{
    TArray<int32> Faces;
    TArray<FColor> Dye;
    TArray<int16> Samples;
    int32 N=0;
    FDZRiderFrames()
    {
        TArray<uint8> Bytes;
        if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("DZRide.bin"))) || Bytes.Num()<16) return;
        FMemoryReader In(Bytes);
        int32 Tag,Count,Indices,Frames;
        In<<Tag<<Count<<Indices<<Frames;
        if(Tag!=1942 || Count!=35121 || Indices!=176418 || Frames!=74 ||
           Bytes.Num()!=16+Indices*4+Count*(4+6*Frames)) return;
        Faces.SetNumUninitialized(Indices); In.Serialize(Faces.GetData(),Indices*4);
        for(int32 I:Faces) if(I<0 || I>=Count) return;
        for(int32 I=0;I<Count;++I){
            uint32 C; In<<C;
            Dye.Add(FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)).ToFColor(false));
        }
        Samples.SetNumUninitialized(Frames*Count*3);
        In.Serialize(Samples.GetData(),Samples.Num()*2);
        if(!In.IsError()) N=Count;
    }
};

/** Interpolate the actual Blender clips at travel speed, keeping tack and rider in phase. */
bool ASurvivalCharacter::AnimateRider(float Dt,double Speed)
{
    static const FDZRiderFrames Clips;
    if(!Clips.N) return false;
    const bool Still=Speed<8.,Fast=Speed>490.;
    const int32 Count=Still?32:Fast?14:28, Start=Still?0:Fast?60:32;
    RiderCycle=FMath::Fmod(RiderCycle+Dt*(Still?.30:Speed/(Fast?483.:260.)),1.);
    const double At=RiderCycle*Count;
    const int32 K=FMath::FloorToInt(At)%Count;
    const int16* A=Clips.Samples.GetData()+3*Clips.N*(Start+K);
    const int16* B=Clips.Samples.GetData()+3*Clips.N*(Start+(K+1)%Count);
    TArray<FVector> Vert,Norm;
    Vert.SetNumUninitialized(Clips.N); Norm.Init(FVector::ZeroVector,Clips.N);
    const double Blend=At-FMath::FloorToDouble(At);
    for(int32 I=0;I<Clips.N;++I){
        const int32 J=3*I;
        Vert[I]=FMath::Lerp(FVector(A[J],A[J+1],A[J+2]),FVector(B[J],B[J+1],B[J+2]),Blend)*.01;
    }
    for(int32 J=0;J<Clips.Faces.Num();J+=3){
        const int32 X=Clips.Faces[J],Y=Clips.Faces[J+1],Z=Clips.Faces[J+2];
        const FVector Normal=FVector::CrossProduct(Vert[Z]-Vert[X],Vert[Y]-Vert[X]);
        Norm[X]+=Normal;Norm[Y]+=Normal;Norm[Z]+=Normal;
    }
    for(auto& Dir:Norm) Dir.Normalize();
    TArray<FColor> Color=Clips.Dye;
    if(DemoWet>.01 || DemoSnow>.01){
        for(int32 I=0;I<Clips.N;++I){
            const double Frost=FMath::Clamp((Norm[I].Z-.48)*2.,0.,1.)*DemoSnow*(Vert[I].Z>118?.88:0.);
            const double Light=(1.-DemoWet*.39)*(1.-Frost);
            auto& C=Color[I];C=FColor(C.R*Light+185*Frost,C.G*Light+201*Frost,C.B*Light+217*Frost);
        }
    }
    if(!RiderMesh){
        RiderMesh=NewObject<UProceduralMeshComponent>(this);
        RiderMesh->SetupAttachment(GetRootComponent());
        RiderMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        RiderMesh->SetCanEverAffectNavigation(false);
        RiderMesh->SetRelativeLocation(FVector(0,0,-GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
        RiderMesh->RegisterComponent();
        RiderMesh->CreateMeshSection(0,Vert,Clips.Faces,Norm,TArray<FVector2D>(),Color,TArray<FProcMeshTangent>(),false);
        RiderMesh->SetMaterial(0,SurvivalArt::Find(TEXT("AvatarV1")));
    }else RiderMesh->UpdateMeshSection(0,Vert,Norm,TArray<FVector2D>(),Color,TArray<FProcMeshTangent>());
    RiderMesh->SetVisibility(true);
    return true;
}

/** Solo regression probe. Rotate the actual boom and record the previous settled frame. */
void ASurvivalCharacter::CameraCheck()
{
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC || !bStyleStarted) return;
    if(bStartingStyle){ EnterWorld();return; }
    const int32 T=++RideTestFrame;
    if(T>660) return;
    const auto Press=[&](FKey Key){
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Pressed,1.f,false,0));
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Released,0.f,false,0));
    };
    if(T==166) Press(EKeys::F10);
    if(T==331) Press(EKeys::F8);
    if(T==496) Press(EKeys::F8);
    if(T==498) Press(EKeys::F10);
    if(T==500) StartCrouch();
    if(T==660) StopCrouch();
    const int32 Mode=(T-1)/165,I=(T-1)%165,Frame=I/15;
    constexpr double Angles[]={0,10,20,45,75,88,-75,18,40,78,0};
    if(I==0) TargetCameraDistance=340.f;
    if(I==90) ZoomCamera(-8.f);
    if(I==120) ZoomCamera(10.f);
    PC->SetControlRotation(FRotator(Angles[Frame],I<90?0.:I<120?140.:270.,0));
    if(I%15!=13) return;
    const auto P=GetActorLocation();
    const auto C=FollowCamera->GetComponentLocation();
    const auto Foot=P.Z-GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(CameraGroundQA),false,this);
    FHitResult Floor;
    const bool Ground=GetWorld()->LineTraceSingleByChannel(Floor,P,P-FVector(0,0,500),ECC_Visibility,Query);
    const double Z=Ground?Floor.ImpactPoint.Z:0.;
    const auto View=FollowCamera->GetComponentRotation();
    UE_LOG(LogTemp,Display,TEXT("GroundQA mode=%d t=%d pitch=%.1f yaw=%.1f foot=%.2f cam=%.2f arm=%.1f dist=%.1f eyeError=%.3f fov=%.2f ground=%d walking=%d ride=%d body=%d crouch=%d"),
        Mode,T,View.Pitch,View.Yaw,Foot-Z,C.Z-Z,CameraBoom->TargetArmLength,(C-P).Size2D(),
        FVector::Dist(C,GetPawnViewLocation()),FollowCamera->FieldOfView,Ground,GetCharacterMovement()->IsMovingOnGround(),RidingDemo,WalkDemo,int(bIsCrouched));
    if(Frame==0 || Frame==3 || Frame==5 || Frame==7 || Frame==9)
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("cam%d-%d.png"),Mode,Frame),false,false);
}

/** Follow a complete walk in solo QA. The film mode keeps the player at the spawn. */
void ASurvivalCharacter::GuideCheck()
{
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC || !Inventory || !bStyleStarted) return;
    if(bStartingStyle){ EnterWorld();return; }
    const int32 T=++RideTestFrame;
    FVector Guide;
    if(!GetMentorLocation(Guide)) return;
    const bool Film=FParse::Param(FCommandLine::Get(),TEXT("GuideFilm"));
    if(T==1){
        GuideOrigin=GetActorLocation();
        TargetCameraDistance=180.f;
    }
    if(!Film && T==112){
        auto Site=Guide+(GuideOrigin-Guide).GetSafeNormal2D()*159.;
        Site.Z=GuideOrigin.Z;
        SetActorLocation(Site,false,nullptr,ETeleportType::TeleportPhysics);
    }
    if(!Film && T==202) SetActorLocation(GuideOrigin,false,nullptr,ETeleportType::TeleportPhysics);
    PC->SetControlRotation(FRotator(-1.,(Guide-GetActorLocation()).Rotation().Yaw,0));
    if(!Film && (T==146 || T==590)){
        const auto Key=T==146?EKeys::E:EKeys::O;
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Pressed,1.f,false,0));
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Released,0.f,false,0));
    }
    if(T%15==0){
        const auto D=Guide-GuideOrigin;
        UE_LOG(LogTemp,Display,TEXT("GuideQA t=%d x=%.1f y=%.1f z=%.1f nearby=%d stage=%d"),
            T,D.X,D.Y,D.Z,FindNearbyMentor()!=nullptr,static_cast<int>(Inventory->GetStory().GetStage()));
    }
    if((Film && T<=640) || T==25 || T==104 || T==140 || T==180 || T==300 || T==362 || T==465 || T==612 || T==820)
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("guide%04d.png"),T),false,false);
}

/** Solo QA only. Approach from the side and use the real interact binding. */
void ASurvivalCharacter::MentorCheck()
{
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC || !Inventory || !bStyleStarted) return;
    if(bStartingStyle){ EnterWorld();return; }
    const int32 T=++RideTestFrame;
    FVector Guide;
    if(T>100 || !GetMentorLocation(Guide)) return;
    if(T==8){
        const auto Direction=(GetActorLocation()-Guide).GetSafeNormal2D().RotateAngleAxis(35.,FVector::UpVector);
        auto Site=Guide+Direction*165.;
        Site.Z=GetActorLocation().Z;
        SetActorLocation(Site,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((-Direction).Rotation());
    }
    if(T>=12 && T<=40)
        PC->SetControlRotation(FRotator(-3.,(Guide-GetActorLocation()).Rotation().Yaw,0));
    if(T==60){
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,EKeys::E,IE_Pressed,1.f,false,0));
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,EKeys::E,IE_Released,0.f,false,0));
    }
    if(T==50 || T==90){
        UE_LOG(LogTemp,Display,TEXT("DZMentor frame=%d nearby=%d stage=%d"),T,
            FindNearbyMentor()!=nullptr,static_cast<int>(Inventory->GetStory().GetStage()));
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/
            (T==50?TEXT("mentor.png"):TEXT("mentor-after.png")),false,false);
    }
}

/** Opt-in packaged regression exercise for solo QA. No checkpoint commands. */
void ASurvivalCharacter::RideCheck()
{
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC || !Inventory || !bStyleStarted) return;
    if(bStartingStyle){ EnterWorld();return; }
    const int32 T=++RideTestFrame;
    const auto Press=[&](FKey Key){
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Pressed,1.f,false,0));
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Released,0.f,false,0));
    };
    PC->SetControlRotation(FRotator(T>=245?-17:-9,T>=70 && T<206?82.:0.,0));
    if(T==21 || T==222) Press(EKeys::F8);
    if(T==120 || T==165 || T==202 || T==210) Press(EKeys::O);
    if(T>84 && T<145){AddMovementInput(FVector::ForwardVector,1.f);StartSprint();}
    if(T==145) StopSprint();
    if(T==232) Press(EKeys::L);
    if(T==245 || T==401) Press(EKeys::B);

    if(T==290) Press(EKeys::LeftMouseButton);
    if(T>=310 && T<380 && T%5==0) Press(EKeys::C);
    if(T==410 || T==449) Press(EKeys::F2);
    if(T==420) Press(EKeys::F3);
    if(T==430) Press(EKeys::F4);
    if(T==440) Press(EKeys::F7);
    if(T==468 || T==520) Press(EKeys::F10);
    if(T==550 || T==585) Press(EKeys::Tab);
    if(T==60 || T==80 || T==103 || T==154 || T==201 || T==276 || T==301 || T==362 || T==567 || T==620){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("ride%d.png"),T),false,false);
        UE_LOG(LogTemp,Display,TEXT("DZCheck %d mount=%d mesh=%d speed=%.1f build=%d wood=%d inventory=%d"),T,RidingDemo,RiderMesh!=nullptr,GetVelocity().Size2D(),bBuildMode,Inventory->CountItem(ESurvivalItem::Wood),bInventoryOpen);
    }
}




/** Offscreen packaged test: route virtual mouse samples and key events through normal input. */
void ASurvivalCharacter::CheckBuilding()
{
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC || !Inventory || !bStyleStarted) return;
    if(bStartingStyle){EnterWorld();return;}
    const int32 T=++RideTestFrame;
    const auto Press=[&](FKey Key){
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Pressed,1.f,false,0));
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Released,0.f,false,0));
    };
    PC->SetControlRotation(FRotator(-14,0,0));
    int32 W,H;PC->GetViewportSize(W,H);
    const FDZPanel G(W,H);
    const auto Click=[&](double X,double Y){TestPointer=FVector2D(G.X+X*G.S,G.Y+Y*G.S);Press(EKeys::LeftMouseButton);};
    if(T==20 || T==230) Press(EKeys::B);
    if(T==27 || T==68 || T==112) Press(EKeys::F);
    if(T==32) TestPointer=FVector2D(G.X+88*G.S,G.Y+300*G.S);
    if(T==43) Click(100,190);
    if(T==60) Press(EKeys::LeftMouseButton);
    if(T==74) Click(218,74);
    if(T==80) TestPointer=FVector2D(G.X+110*G.S,G.Y+181*G.S);
    if(T==89) Press(EKeys::Down);
    if(T==93) Press(EKeys::Enter);
    if(T==104) Press(EKeys::MiddleMouseButton);
    if(T==116) Press(EKeys::Left);
    if(T==118) Click(407,115);
    if(T==120) TestPointer=FVector2D(G.X+210*G.S,G.Y+410*G.S);
    if(T==132) Press(EKeys::RightMouseButton);
    if(T==135) Press(EKeys::R);
    if(T==140 || T==172) Press(EKeys::RightMouseButton);
    if(T==155) Press(EKeys::LeftMouseButton);
    if(T==175) Press(EKeys::F);
    if(T==180) Click(400,115);
    if(T==183) Click(390,74);
    if(T==188) Click(210,410);
    if(T==190 || T==194) Press(EKeys::R);
    if(T==192) Press(EKeys::L);
    if(T==198) Press(EKeys::LeftMouseButton);
    if(T==206) Press(EKeys::F);
    if(T>=208 && T<=220 && T%2==0) Press(EKeys::Q);
    if(T==225) Press(EKeys::F);
    if(T%5==0 && T<=235){
        int32 N=0;for(TActorIterator<ASurvivalBuildActor> It(GetWorld());It;++It) if(It->IsPlayerBuilt()) ++N;
        UE_LOG(LogTemp,Display,TEXT("HammerQA %d window=%d page=%d focus=%d plan=%d amount=%d erase=%d placed=%d wood=%d variant=%d gold=%d"),T,BuildPointer(),PageIndex,FocusRecipe,int(BuildPiece),Affordable(int(BuildPiece)),Removing,N,Inventory->CountItem(ESurvivalItem::Wood),BuildFinish,Inventory->CountItem(ESurvivalItem::Gold));
    }

    if(T==240) Press(EKeys::Escape);
    if(T%10==0 && T<=220){
        int32 N=0;
        for(TActorIterator<ASurvivalBuildActor> It(GetWorld());It;++It) if(It->IsPlayerBuilt()){
            ++N;
            if(T==150) UE_LOG(LogTemp,Display,TEXT("Assembly %d %s yaw %.0f"),int(It->GetPiece()),*It->GetActorLocation().ToString(),It->GetActorRotation().Yaw);
        }
        UE_LOG(LogTemp,Display,TEXT("Builder %d selected=%d placed=%d wood=%d stone=%d cursor=%d"),T,int(BuildPiece),N,Inventory->CountItem(ESurvivalItem::Wood),Inventory->CountItem(ESurvivalItem::Stone),BuildPointer());
    }
    if(T==39 || T==56 || T==85 || T==101 || T==125 || T==149 || T==164 || T==179 || T==205 || T==211 || T==215 || T==219 || T==235 || T==260)
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("build%d.png"),T),false,false);
}

/** Send ordinary inputs, with an isolated checkpoint for the second process. */
void ASurvivalCharacter::CheckWear(){
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC || !Inventory || !bStyleStarted) return;
    const bool Load=FParse::Param(FCommandLine::Get(),TEXT("WearLoad"));
    const int32 T=++RideTestFrame;
    const auto Press=[&](FKey Key){
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Pressed,1.f,false,0));
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Released,0.f,false,0));
    };
    if(T==6) Press(Load?EKeys::F6:EKeys::Enter);
    if(bStartingStyle){if(T==30) UE_LOG(LogTemp,Error,TEXT("WearQA creator still active"));return;}
    PC->SetControlRotation(FRotator(-27,0,0));
    if(!Load){
        if(T==20 || T==44 || T==90) Press(EKeys::B);
        if(T==25) Press(EKeys::F);
        if(T==30 || T==34){
            int32 W,H;PC->GetViewportSize(W,H);
            const FDZPanel G(W,H);
            TestPointer=FVector2D(G.X+(T==30?409:100)*G.S,G.Y+(T==30?118:190)*G.S);
            Press(EKeys::LeftMouseButton);
        }
        if(T==39 || T==57 || T==75) Press(EKeys::LeftMouseButton);
        if(T==49) Press(EKeys::Five);
        if(T==101) Press(EKeys::F5);
    }else{
        if(T==18 || T==70) Press(EKeys::B);
        if(T==35 || T==49 || T==61) Press(EKeys::H);
        if(T==76) Press(EKeys::Five);
        if(T==158 || T==187) Press(EKeys::B);
        if(T==161) Press(EKeys::F);
        if(T==165) Press(EKeys::Left);
        if(T==170){
            int32 W,H;PC->GetViewportSize(W,H);
            const FDZPanel G(W,H);
            TestPointer=FVector2D(G.X+100*G.S,G.Y+190*G.S);
            Press(EKeys::LeftMouseButton);
        }
        if(T==173) Press(EKeys::L);
        if(T==180) Press(EKeys::LeftMouseButton);
        if(T==196 || T==212) Press(EKeys::E);
        if(T==192 || T==202 || T==218){
            for(TActorIterator<ASurvivalBuildActor> It(GetWorld());It;++It) if(It->IsPlayerBuilt())
                UE_LOG(LogTemp,Display,TEXT("CandleQA t=%d type=%d lit=%d"),T,int(It->GetPiece()),It->IsLit());
        }
        if(T==85 || T==105 || T==125 || T==145) Press(EKeys::LeftMouseButton);
    }
    if(T%5==0 && T<=160){
        int Count=0,HP=-1,Finish=-1;
        for(TActorIterator<ASurvivalBuildActor> It(GetWorld());It;++It) if(It->IsPlayerBuilt()){
            ++Count;HP=SurvivalBuild::Strength(It->GetPiece(),It->Surface())-It->Wear;Finish=It->Surface();
        }
        UE_LOG(LogTemp,Display,TEXT("WearQA t=%d count=%d hp=%d finish=%d wood=%d gold=%d build=%d aim=%d reach=%d"),T,Count,HP,Finish,
            Inventory->CountItem(ESurvivalItem::Wood),Inventory->CountItem(ESurvivalItem::Gold),bBuildMode,AimedPiece()!=nullptr,SwingPiece()!=nullptr);
    }
    if(T==42 || T==68 || T==97 || (Load && (T==28 || T==45 || T==57 || T==155 || T==204 || T==220)))
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("wear%d_%d.png"),int(Load),T),false,false);
}

/** Validate every socket in a strip before any actor or material is committed. */
bool ASurvivalCharacter::PlanStrip(TArray<FVector>& Centers,FVector& Extent,FQuat& Rotation) const
{
    FVector Start;
    if(!FindBuildSite(Start,Extent,Rotation)) return false;
    Centers.Add(Start);
    const auto Across=Rotation.GetRightVector()*SurvivalBuild::Grid;
    for(int I=1;I<Strip;++I){
        const auto Wanted=Start+Across*(I==1?1.:-1.);
        FVector Site,Half;
        FQuat Pose;
        if(!FindBuildSite(Site,Half,Pose,&Wanted) || !Site.Equals(Wanted,1.)) return false;
        Centers.Add(Site);
    }
    return true;
}

/** All panels are staged before charging. A failed stage leaves no paid parts or costs. */
void ASurvivalCharacter::PlaceStrip()
{
    TArray<FVector> Sites;
    FVector Half;FQuat Turn;
    if(!PlanStrip(Sites,Half,Turn)){Inventory->SetNotice(TEXT("Rząd zablokowany. Zmień kierunek lub wybierz mniej pól."));return;}
    auto Remaining=Inventory->Model;
    if(!Inventory->AllowsConstruction() || !SurvivalBuild::SpendStrip(Remaining,BuildPiece,BuildFinish,Strip)){
        Inventory->SetNotice(TEXT("Za mało materiałów na cały rząd."));return;
    }
    TArray<ASurvivalBuildActor*> Created;
    FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    for(const auto& Site:Sites){
        auto* A=GetWorld()->SpawnActor<ASurvivalBuildActor>(ASurvivalBuildActor::StaticClass(),Site,Turn.Rotator(),Params);
        if(!IsValid(A)){for(auto* Prior:Created) Prior->Destroy();return;}
        A->SetPiece(BuildPiece,BuildFinish);
        Created.Add(A);
    }
    for(auto* A:Created) A->MarkPaid();
    Inventory->Model=Remaining;
    Inventory->SetNotice(FString::Printf(TEXT("Położono %d pola. Powierzchnia %d m²."),Strip,Strip*4));
    Inventory->ReportProgress(Inventory->Story.Built(BuildPiece));
}

/** One successful backpack insertion pays the entire regional recipe. */
void ASurvivalCharacter::MakeRegional(){
    if(!Workshop || !Atlas || !Valley.IsValid() || !Inventory || !Vitals ||
        Vitals->GetVitals().Health<=0 || GetNetMode()!=NM_Standalone)return;
    const int K=DzHabitat::Order[RecipeRank];
    if(ArmourTab==4){
        const auto Made=DzExpedition::forge(LocalGoods,Inventory->Model,SmithChoice,ArmourRow);
        if(Made==DzExpedition::Result::Done)WorkshopNote=FString(TEXT("+1  "))+USurvivalInventoryComponent::PieceName(SurvivalInventory::HistoricalPart(SmithChoice,ArmourRow));
        else WorkshopNote=Made==DzExpedition::Result::Missing?TEXT("Brakuje składników"):TEXT("Brak miejsca w plecaku");
        Inventory->SetNotice(WorkshopNote);
        return;
    }
    if(ArmourTab){
        const auto Plan=DzExpedition::pattern(K,ArmourTab-1,ArmourRow);
        const auto Sewn=DzExpedition::sew(LocalGoods,K,ArmourTab-1,ArmourRow,[this](SurvivalInventory::Item Id){
            return Inventory->Model.Add(Id,1)==1;
        });
        if(Sewn==DzExpedition::Result::Done)WorkshopNote=FString(TEXT("+1  "))+USurvivalInventoryComponent::PieceName(Plan.output);
        else WorkshopNote=Sewn==DzExpedition::Result::Missing?TEXT("Brakuje składników"):TEXT("Brak miejsca w plecaku");
        Inventory->SetNotice(WorkshopNote);
        return;
    }
    const auto Result=DzExpedition::make(LocalGoods,K,RecipeChoice,[this](SurvivalInventory::Item Product){
        return Inventory->AddItem(static_cast<ESurvivalItem>(Product),1)==1;
    });
    if(Result==DzExpedition::Result::Done){
        WorkshopNote=FString(TEXT("W plecaku   +1  "))+USurvivalInventoryComponent::ItemName(
            static_cast<ESurvivalItem>(DzExpedition::Products[K][RecipeChoice]));
        Inventory->SetNotice(WorkshopNote);
    }else WorkshopNote=Result==DzExpedition::Result::Missing?TEXT("Brakuje składników"):TEXT("Brak miejsca w plecaku");
}

void ASurvivalCharacter::WorkshopInput(){
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC)return;
    const auto Press=[&](FKey KeyCode){return PC->WasInputKeyJustPressed(KeyCode);};
    const int Dx=int(Press(EKeys::Right))-int(Press(EKeys::Left));
    const int Dy=int(Press(EKeys::Down))-int(Press(EKeys::Up));
    if(Dx || Dy)WorkshopNote.Reset();
    if(ArmourTab==4){
        constexpr int32 SuitCount=SurvivalInventory::HistoricalCount;
        SmithChoice=(SmithChoice+Dx+SuitCount)%SuitCount;
    }
    else RecipeRank=(RecipeRank+Dx+DzHabitat::Count)%DzHabitat::Count;
    if(Press(EKeys::V)){ArmourTab=(ArmourTab+1)%5;WorkshopNote.Reset();}
    if(ArmourTab){
        ArmourRow=(ArmourRow+Dy+6)%6;
        if(ArmourTab!=4 && Press(EKeys::J))Inventory->Outfit.ArmourCut=(Inventory->Outfit.ArmourCut+1)%5;
        if(Press(EKeys::Comma))Inventory->Outfit.Fabric=(Inventory->Outfit.Fabric+1)%11;
        if(Press(EKeys::Period))Inventory->Outfit.Trim=(Inventory->Outfit.Trim+1)%11;
        if(Press(EKeys::BackSpace))Inventory->Outfit.Fabric=Inventory->Outfit.Trim=0;
    }else RecipeChoice=(RecipeChoice+Dy+DzExpedition::Recipes)%DzExpedition::Recipes;
    if(Press(EKeys::Enter) && !PC->IsInputKeyDown(EKeys::LeftAlt) && !PC->IsInputKeyDown(EKeys::RightAlt))MakeRegional();
}

void ASurvivalCharacter::GatherLocal()
{
    if(!Inventory || !Vitals || Vitals->GetVitals().Health<=0.f || RidingDemo || bClimbing) return;
    TArray<ASurvivalResourceActor*> Nearby;
    const auto Origin=GetPawnViewLocation();
    for(TActorIterator<ASurvivalResourceActor> It(GetWorld());It;++It){
        if(FVector::DistSquared(GetActorLocation(),It->GetActorLocation())<=250.*250.) Nearby.Add(*It);
    }
    Nearby.Sort([&](const ASurvivalResourceActor& A,const ASurvivalResourceActor& B){
        return FVector::DistSquared(Origin,A.GetActorLocation())<FVector::DistSquared(Origin,B.GetActorLocation());
    });
    FString Found;
    if(Valley.IsValid() && GetNetMode()==NM_Standalone){
        const auto Base=Valley->ValleyOrigin;
        const auto Here=GetActorLocation()-Base;
        const int K=DzHabitat::At(Here.X,Here.Y);
        if(K>=0)for(int N=0;N<DzLoot::Nodes;++N){
            const auto P=DzLoot::Spot(K,N);
            const FVector Aim(P.x,P.y,DzValley::SurfaceZ(P.x,P.y)+55.);
            if(LocalGoods.wait[K][N] || FVector::DistSquared(Here,Aim)>250.*250.)continue;
            FCollisionQueryParams Ray(SCENE_QUERY_STAT(BiomeGather),false,this);
            if(GetWorld()->LineTraceTestByChannel(Origin,Base+Aim,ECC_Visibility,Ray))continue;
            const int Old=LocalGoods.stock[K][2];
            if(!LocalGoods.gather(K,N,FMath::RandRange(0,99)))continue;
            Found=FString(TEXT("+1 "))+UTF8_TO_TCHAR(DzLoot::Goods[K][N%2]);
            if(LocalGoods.stock[K][2]>Old)Found+=FString(TEXT("   +1 "))+UTF8_TO_TCHAR(DzLoot::Goods[K][2]);
        }
    }
    int Taken=0;
    for(auto* Drop:Nearby){
        if(!IsValid(Drop)) continue;
        FHitResult Hit;
        FCollisionQueryParams Trace(SCENE_QUERY_STAT(ValleyGather),false,this);
        if(GetWorld()->LineTraceSingleByChannel(Hit,Origin,Drop->GetActorLocation(),ECC_Visibility,Trace) && Hit.GetActor()!=Drop) continue;
        const int Before=Drop->Quantity;
        Drop->Collect(Inventory);
        Taken+=Before-Drop->Quantity;
    }
    if(!Found.IsEmpty()){Inventory->SetNotice(Found);return;}
    Inventory->SetNotice(Taken?FString::Printf(TEXT("Zebrano %d szt. do plecaka."),Taken):FString(TEXT("Brak dostępnych przedmiotów lub miejsca w plecaku.")));
}


/** Offscreen solo regression: test the mesh, travel to a deposit, gather, build and restore. */
void ASurvivalCharacter::ValleyCheck()
{
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC || !Inventory || !bStyleStarted || !Valley.IsValid()) return;
    const int T=++RideTestFrame;
    const bool Load=FParse::Param(FCommandLine::Get(),TEXT("ValleyLoad"));
    const auto Press=[&](FKey Key){
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Pressed,1.f,false,0));
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Released,0.f,false,0));
    };
    if(T==6) Press(Load?EKeys::F6:EKeys::Enter);
    if(bStartingStyle) return;
    const auto Base=Valley->ValleyOrigin;
    if(T==12){
        int Hits=0;
        for(int X:{-49950,-24800,0,24800,49950}) for(int Y:{-49950,-24800,0,24800,49950}){
            const auto XY=Base+FVector(X,Y,0);
            FHitResult Hit;FCollisionQueryParams Trace(SCENE_QUERY_STAT(RegionCheck),false,this);
            if(GetWorld()->LineTraceSingleByChannel(Hit,XY+FVector(0,0,3000),XY-FVector(0,0,1500),ECC_Visibility,Trace)
                && Hit.GetActor()==Valley.Get() && FMath::Abs(Hit.ImpactPoint.Z-Base.Z-DzValley::Height(X,Y))<10.) ++Hits;
        }
        UE_LOG(LogTemp,Display,TEXT("RegionQA terrain=%d/25"),Hits);
    }
    if(!Load){
        if(T==18) Press(EKeys::M);
        if(T==24) Press(EKeys::N);
        if(T==45) Press(EKeys::M);
        if(T==50){
            SetActorLocation(Base+FVector(4840,5000,DzValley::Height(5000,5000)+94),false,nullptr,ETeleportType::TeleportPhysics);
            PC->SetControlRotation(FRotator(-30,0,0));
        }
        if(T==78 || T==86) Press(EKeys::U);
        if(T==94){Press(EKeys::B); PC->SetControlRotation(FRotator(-18.,0,0));}
        if(T==102) Press(EKeys::Y);
        if(T==130 || T==136) Press(EKeys::LeftMouseButton);
        if(T==148) Press(EKeys::B);
        if(T==156) Press(EKeys::F5);
    }
    if(T==35 || T==73 || T==89 || T==123 || T==144 || T==165){
        int Built=0,Drops=0,Nodes=0;
        FVector First=FVector::ZeroVector;double Gap=0.;
        for(TActorIterator<ASurvivalBuildActor> It(GetWorld());It;++It) if(It->IsPlayerBuilt()){
            if(Built++) Gap=FVector::Dist(First,It->GetActorLocation());else First=It->GetActorLocation();
        }
        for(TActorIterator<ASurvivalResourceActor> It(GetWorld());It;++It) ++Drops;
        for(TActorIterator<ASurvivalHarvestActor> It(GetWorld());It;++It) ++Nodes;
        UE_LOG(LogTemp,Display,TEXT("RegionQA load=%d t=%d wood=%d stone=%d drops=%d nodes=%d built=%d gap=%.1f strip=%d walking=%d"),
            Load,T,Inventory->CountItem(ESurvivalItem::Wood),Inventory->CountItem(ESurvivalItem::Stone),
            Drops,Nodes,Built,Gap,Strip,GetCharacterMovement()->IsMovingOnGround());
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("valley%d-%d.png"),Load,T),false,false);
    }
}

/** Use two fresh trees, a real craft, talent purchase and separate save/load processes. */
void ASurvivalCharacter::CheckHeroProgress()
{
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC || !Inventory || !bStyleStarted) return;
    const bool Reload=FParse::Param(FCommandLine::Get(),TEXT("DZHeroLoad"));
    const int32 Frame=++HeroTestTick;
    if(Frame==1){
        if(Reload) LoadWorld();
        else EnterWorld();
    }
    if(Frame==12 && !Reload){
        Inventory->TalkToMentor();
        for(int TreeIndex=0;TreeIndex<2;++TreeIndex){
            SurvivalHarvest::Node TreeNode;
            for(int I=0;I<SurvivalHarvest::Hits;++I) TreeNode.Strike(SurvivalHarvest::Tool::Axe);
            TreeNode.Advance(2.);
            for(int I=0;I<SurvivalHarvest::Cuts;++I) TreeNode.Strike(SurvivalHarvest::Tool::Axe);
            Inventory->CollectHarvest(TreeNode);
        }
        Inventory->Craft(0,3);
        Inventory->PracticeHero(DzHero::Battle);
    }
    // Send real game input events to the same click action used by the player.
    const auto Click=[&](float X,float Y){
        SampleTreeMouse(X,Y);
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,EKeys::LeftMouseButton,IE_Pressed,1.f,false,0));
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,EKeys::LeftMouseButton,IE_Released,0.f,false,0));
    };
    if(Frame==17){ToggleHeroSheet();SampleTreeMouse(133,471);}
    if(Frame==18 && !Reload) Click(133,471);
    if(Frame==20 && !Reload){
        TreeMouseQA=HeroSelection==0 && HeroPreview==2 && Inventory->HeroStats().Free()==2;
        SampleTreeMouse(148,686);
    }
    if(Frame==22 && !Reload){
        TreeMouseQA=TreeMouseQA && TreeHover==0 && HeroPreview==0 && Inventory->HeroStats().Free()==2;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Mysz.png"),false,false);
    }
    if((Frame==23 || Frame==25) && !Reload)Click(148,686);
    if(Frame==26){
        SampleTreeMouse(148,686);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Poziomy.png"),false,false);
    }
    if(Frame==27)Click(710,859);
    if(Frame==29 && !Reload)Click(133,679);
    if(Frame==31 && !Reload)SampleTreeMouse(363,679);
    if(Frame==32 && !Reload)Click(1335,730);
    if(Frame==34) {
        TreeMouseQA=TreeMouseQA && AttributesOpen && !HeldNode.IsValid() && !CombatHeld(EKeys::LeftMouseButton);
        UE_LOG(LogTemp,Display,TEXT("TreeMouseQA ok=%d reload=%d"),int(TreeMouseQA),int(Reload));
    }
    if(Frame==35)Click(710,859);
    if(Frame==36 && !Reload) {
        for(int I=0;I<5;++I) Inventory->PracticeHero(DzHero::Battle);
        Inventory->Training.Invest(DzHero::Strength,Inventory->GetStory());
        for(int I=0;I<3;++I) Inventory->PracticeHero(DzHero::Battle);
        Click(133,679);
    }
    if(Frame==38 && !Reload)Click(363,679);
    if(Frame==40 && !Reload)Click(737,679);
    if(Frame==42 && !Reload)Click(967,679);
    // Unreal dispatches queued button events after this tick. Save only confirmed purchases.
    if(Frame==45 && !Reload && Inventory->HeroStats().Field[3]==1)SaveWorld();
    // Exercise the real solo checkpoint in two isolated QA processes.
    if(Frame==44 && !Reload){
        Exploration.explore(18200,5100);
        for(int K=0;K<DzHabitat::Count;++K){
            for(int N=0;N<DzLoot::Nodes;++N)LocalGoods.gather(K,N,N==0?0:99);
            for(int Roll:{0,50,75})LocalGoods.hunt(K,Roll);
        }
    }
    if(Frame==50){
        bool LootOk=Exploration.visible(18200,5100) && !Exploration.visible(-47000,43000);
        for(int K=0;K<DzHabitat::Count;++K){
            for(int N=0;N<DzLoot::Nodes;++N){
                const auto Spot=DzLoot::Spot(K,N);
                LootOk=LootOk && DzHabitat::At(Spot.x,Spot.y)==K && LocalGoods.wait[K][N]>0;
            }
            for(int ItemIndex=0;ItemIndex<DzLoot::Columns;++ItemIndex)
                LootOk=LootOk && LocalGoods.stock[K][ItemIndex]==(ItemIndex<2?4:1);
        }
        UE_LOG(LogTemp,Display,TEXT("LocalLootQA ok=%d reload=%d sites=80 goods=60"),int(LootOk),int(Reload));
    }
    if(Frame==44)SampleTreeMouse(751,583);
    if(Frame==46 && !Reload)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Survival.png"),false,false);
    if(Frame==47){
        AttributesOpen=1;
        SampleTreeMouse(148,583);
    }
    if(Frame==48)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Chwyt.png"),false,false);
    if(Frame==49)AttributesOpen=2;
    if(Frame==50){
        const auto& P=Inventory->HeroStats();
        const bool TraitsOk=AttributesOpen==2 && P.Attributes[DzHero::Strength]==2 && P.Mastery(4,0)==4 && P.Mastery(4,1)==3 &&
            P.Attributes[DzHero::Dexterity]==1 && P.AttributePoints()==6 && P.Passive()==0 && P.Field[0]==1 && P.Field[1]==1 && P.Field[2]==1 && P.Field[3]==1;
        UE_LOG(LogTemp,Display,TEXT("TraitsQA ok=%d reload=%d chapter=%d ranks=%d,%d,%d,%d free=%d passive=%d"),int(TraitsOk),int(Reload),AttributesOpen,P.Field[0],P.Field[1],P.Field[2],P.Field[3],P.Free(),P.Passive());
        const bool Ok=TreeMouseQA && TraitsOk && SheetVisible() && P.Total()==90 && P.Level()==10 && P.Free()==6 && P.Bonus(DzHero::Wood)==6;
        UE_LOG(LogTemp,Display,TEXT("DZHeroQA ok=%d reload=%d xp=%d level=%d wood=%d"),int(Ok),int(Reload),P.Total(),P.Level(),P.Bonus(DzHero::Wood));
        ToggleHeroSheet();
    }
    // Capture live screens only in the isolated packaged regression run.
    if(Frame>=51)FieldQA(Frame);
    if(Frame==54)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("HUD.png"),false,false);
    if(Frame==57)ToggleInventory();
    if(Frame==69){
        auto* DisplayHUD=Cast<ASurvivalHUD>(PC->GetHUD());
        const int32 Slot=DisplayHUD?DisplayHUD->InventorySlotAt(265,260):-1;
        UE_LOG(LogTemp,Display,TEXT("LedgerQA pack=%d slot=%d"),int(bInventoryOpen),Slot);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Plecak.png"),false,false);
    }
    if(Frame==72)ToggleInventory();
    if(Frame==74)ToggleJournal();
    if(Frame==77)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Dziennik.png"),false,false);
    if(Frame==80)ToggleJournal();
    if(Frame==82)MenuVisible=true; // Inspect the menu without suspending the QA clock.
    if(Frame==86)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Menu.png"),false,false);
    if(Frame==90){MenuVisible=false;Atlas=true;Survey=2;}
    if(Frame==94 && Atlas && Valley.IsValid())FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Mapa.png"),false,false);
    if(Frame==106){Atlas=false;Survey=0;ToggleStyle();}
    if(Frame==110)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Kreator.png"),false,false);
    if(Frame==114){ToggleInventory();ToggleBuild();OpenPlans(true);}
    if(Frame==119)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Budowa.png"),false,false);
    if(Frame==122){OpenPlans(false);ToggleBuild();}
    if(Frame>=125)CheckMarketUI(Frame);
}

/** Queue pointer gestures exactly as in the packaged mouse regression for talents. */
void ASurvivalCharacter::FieldQA(int32 Frame)
{
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC)return;
    const auto Event=[&](FKey Key,bool Down){
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,0));
    };
    const auto Click=[&](float X,float Y){
        TestPointer=FVector2D(X,Y);
        Event(EKeys::LeftMouseButton,true);
        Event(EKeys::LeftMouseButton,false);
    };
    if(Frame==51){TestPointer=FVector2D(622,844);Event(EKeys::LeftAlt,true);}
    if(Frame==53)Click(622,844);
    if(Frame==55){
        UE_LOG(LogTemp,Display,TEXT("FieldQA belt=%d slot=%d"),int(BeltPointer),SelectedSlot);
        Event(EKeys::LeftAlt,false);
    }
    if(Frame==59 || Frame==63){TestPointer=FVector2D(265,Frame==59?430:260);Event(EKeys::LeftMouseButton,true);}
    if(Frame==61){TestPointer=FVector2D(731,844);Event(EKeys::LeftMouseButton,false);}
    if(Frame==62){
        UE_LOG(LogTemp,Display,TEXT("FieldQA moved=%d"),int(Inventory->GetSlot(4).Count==0 && Inventory->GetSlot(3).Count==DragCount && int(Inventory->GetSlot(3).Type)==DragType && DragCount>0));
    }

    if(Frame==65){TestPointer=FVector2D(1087,844);Event(EKeys::LeftMouseButton,false);}
    if(Frame==67){
        UE_LOG(LogTemp,Display,TEXT("FieldQA rejected=%d"),int(Inventory->GetSlot(0).Count==DragCount && int(Inventory->GetSlot(0).Type)==DragType && DragFrom<0));
        TestPointer=FVector2D(265,260);Event(EKeys::LeftMouseButton,true);
    }
    if(Frame==68)TestPointer=FVector2D(622,844);
    if(Frame==70)Event(EKeys::LeftMouseButton,false);
    if(Frame==71){
        const bool Swapped=Inventory->GetSlot(0).Type==SurvivalInventory::Item::Wood &&
            Inventory->GetSlot(2).Type==SurvivalInventory::Item::Food;
        UE_LOG(LogTemp,Display,TEXT("FieldQA swapped=%d"),int(Swapped));
    }
    if(Frame==91)Click(610,345);
    if(Frame==93)TestPointer=FVector2D(728,402);
    if(Frame==94)UE_LOG(LogTemp,Display,TEXT("FieldQA pin=%d"),MapChoice.Pin);
    if(Frame==95)Click(1030,465);
    if(Frame==97)UE_LOG(LogTemp,Display,TEXT("FieldQA survey=%d"),Survey);
    // Exercise the same modifier as the player in both packaged QA sessions.
    if(Frame==96)Event(EKeys::LeftShift,true);
    if(Frame==99 && Atlas && PC->IsInputKeyDown(EKeys::LeftShift))
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Sakwa.png"),false,false);
    if(Frame==100)Event(EKeys::LeftShift,false);
    if(Frame==98 || Frame==100 || Frame==104){
        if(Frame==104){Atlas=true;FieldInput();}
        const FKey Key=Frame==98?EKeys::Right:Frame==100?EKeys::Enter:EKeys::Delete;
        Event(Key,true);Event(Key,false);
    }
    if(Frame==102){
        UE_LOG(LogTemp,Display,TEXT("MapQA focus=%d pin=%d survey=%d"),MapChoice.Focus,MapChoice.Pin,Survey);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("MapaKlawiatura.png"),false,false);
    }
    if(Frame==103){
        Atlas=false;FieldInput();
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("MapaTrop.png"),false,false);
    }
    if(Frame==106)UE_LOG(LogTemp,Display,TEXT("MapQA cleared=%d survey=%d"),int(MapChoice.Pin==-1),Survey);
    if(Frame==126)Click(420,298);
    if(Frame==128)Click(1240,670);
    if(Frame==132)Click(1110,310);
}

/** Run only after the isolated QA checkpoint. Never write these fixtures to disk. */
void ASurvivalCharacter::CheckMarketUI(int32 Frame)
{
    if(Frame==125){
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        for(auto Kind:{SurvivalBuild::Piece::Storage,SurvivalBuild::Piece::Market}){
            const auto Place=GetActorLocation()+FVector(1800,Kind==SurvivalBuild::Piece::Market?600:-600,0);
            auto* Built=GetWorld()->SpawnActor<ASurvivalBuildActor>(ASurvivalBuildActor::StaticClass(),Place,FRotator::ZeroRotator,Params);
            if(Built){Built->SetPiece(Kind,0);Built->MarkPaid();}
        }
        ToggleTown();
        TownAction=0;
    }
    for(TActorIterator<ASurvivalClimateDirector> It(GetWorld());It;++It){
        auto& Stock=It->Settlement;
        if(Frame==125){
            Stock.Boards=8;Stock.Coins=10;Stock.Stock[1]=6;

            It->TownAccumulator=1.;
        }
        if(Frame==131){
            UE_LOG(LogTemp,Display,TEXT("MarketQA sale boards=%d coins=%d food=%d"),Stock.Boards,Stock.Coins,Stock.Stock[1]);
            It->TownAccumulator=1.;
        }
        if(Frame>134 && TownAction==int(DzWorld::Action::Buy) && GetWorld()->GetTimeSeconds()>=NextTownUse && Stock.Coins==12){
            TestPointer=FVector2D(1240,670);
            InventoryClick();
            It->TownAccumulator=1.;
        }
        if(Frame>135 && !MarketCaptured && TownAction==int(DzWorld::Action::Buy) && Stock.Coins==9 && It->TownAccumulator<1.){
            UE_LOG(LogTemp,Display,TEXT("MarketQA buy boards=%d coins=%d food=%d"),Stock.Boards,Stock.Coins,Stock.Stock[1]);
            TestPointer=FVector2D(1110,310);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Handel.png"),false,false);
            MarketCaptured=true;
            break;
        }
        break;
    }
    if(Frame==300){
        UKismetSystemLibrary::QuitGame(this,Cast<APlayerController>(Controller),EQuitPreference::Quit,false);
    }
}

/** Suppress the system pointer only while the chart draws its own cursor. */
void ASurvivalCharacter::SetTreeCursor(bool Open)
{
    HeldNode.Reset();
    if(auto* PC=Cast<APlayerController>(Controller)){
        PC->CurrentMouseCursor=Open?EMouseCursor::None:EMouseCursor::Default;
        BuilderInput();
    }
}

/** Resolve the same letterboxing as DrawSkillAtlas, including after a resize. */
void ASurvivalCharacter::ReadTreePointer(bool Click)
{
    auto* PC=Cast<APlayerController>(Controller);
    float X=0,Y=0;
    if(!PC || !PointerXY(X,Y)){TreePointer(-1,-1,false);return;}
    int32 W=0,H=0;
    PC->GetViewportSize(W,H);
    const auto At=DzTree::ToBoard(X,Y,W,H);
    TreePointer(At.X,At.Y,Click);
}

/** Position the packaged test's virtual pointer using the live viewport. */
void ASurvivalCharacter::SampleTreeMouse(float X,float Y)
{
    if(auto* PC=Cast<APlayerController>(Controller)){
        int32 W=0,H=0;
        PC->GetViewportSize(W,H);
        const float S=FMath::Min(W/1600.f,H/900.f);
        TestPointer=FVector2D(W*.5f+(X-800)*S,H*.5f+(Y-450)*S);
        ReadTreePointer(false);
    }
}

/** Keep the overlay out of menus, construction and character creation. */
bool ASurvivalCharacter::SheetVisible() const
{
    return HeroSheetOpen && Inventory && Vitals && Vitals->GetVitals().Health>0.f &&
        (GetNetMode()==NM_Standalone || LanBound) && !MenuVisible && !bStartingStyle && !bBuildMode &&
        !bInventoryOpen && !bJournalOpen;
}

/** A rejected open request must not unexpectedly surface later. */
void ASurvivalCharacter::ToggleHeroSheet()
{
    HeroPreview=-1;
    HeroSheetOpen=!HeroSheetOpen;
    if(!SheetVisible()) HeroSheetOpen=false;
    if(!HeroSheetOpen) AttributesOpen=false;
    TreeX=TreeY=-1.f;
    TreeHover=-1;
    SetTreeCursor(HeroSheetOpen);
}

/** Preserve the selected row while paging. */
void ASurvivalCharacter::ToggleAttributes()
{
    if(SheetVisible()){AttributesOpen=(AttributesOpen+1)%3;HeroPreview=-1;TreeHover=-1;}
}

/** PgUp previews the three symbols in order, even when the last is locked. */
void ASurvivalCharacter::InspectHeroNode()
{
    if(!SheetVisible()) return;
    const int Active=HeroPreview<0?DzTree::Next(Inventory->HeroStats(),HeroSelection,AttributesOpen):HeroPreview;
    HeroPreview=(Active+1)%5;TreeHover=-1;
}

/** Wrap around at the beginning of the skill list. */
void ASurvivalCharacter::PreviousDiscipline()
{
    if(SheetVisible()){HeroPreview=-1;TreeHover=-1;}
    if(SheetVisible()) HeroSelection=(HeroSelection+DzHero::Count-1)%DzHero::Count;
}

/** Wrap around at the end of the skill list. */
void ASurvivalCharacter::NextDiscipline()
{
    if(SheetVisible()){HeroPreview=-1;TreeHover=-1;}
    if(SheetVisible()) HeroSelection=(HeroSelection+1)%DzHero::Count;
}

/** Only an active story character can spend a point. */
void ASurvivalCharacter::TrainHero()
{
    if(!SheetVisible() || !DzTree::Current(Inventory->HeroStats(),HeroSelection,AttributesOpen,HeroPreview)) return;
    if(TreeHover<0) HeroPreview=-1;
    if(GetNetMode()!=NM_Standalone){
        const auto& P=Inventory->HeroStats();
        ServerTrainHero(HeroSelection+(AttributesOpen==2?4:0),AttributesOpen==1,DzTree::Grade(P,HeroSelection,AttributesOpen));
        return;
    }
    if(!HasAuthority()) return;
    if(AttributesOpen==2) Inventory->Training.Explore(HeroSelection,Inventory->Training.Field[HeroSelection],Inventory->GetStory());
    else if(AttributesOpen) Inventory->Training.Invest(HeroSelection,Inventory->GetStory());
    else if(DzHero::Discovered(HeroSelection,Inventory->GetStory()))
        Inventory->Training.Train(HeroSelection);
}


/** Focus on hover, never spend on movement. Pin the clicked step even after a replicated update. */
void ASurvivalCharacter::TreePointer(float X,float Y,bool Click)
{
    if(!SheetVisible() || (!Click && TreeX==X && TreeY==Y))return;
    TreeX=X;TreeY=Y;
    TreeHover=DzTree::Hit({X,Y});
    const bool Node=TreeHover>=0 && TreeHover<DzTree::PageButton;
    if(Node){
        HeroSelection=TreeHover/5;
        HeroPreview=TreeHover%5;
    }
    if(!Click)return;
    if(TreeHover==DzTree::PageButton){ToggleAttributes();return;}
    if(TreeHover==DzTree::CloseButton){ToggleHeroSheet();return;}
    if(!Node && TreeHover!=DzTree::SpendButton)return;
    const auto& P=Inventory->HeroStats();
    if(!DzTree::CanClick(P,Inventory->GetStory(),HeroSelection,AttributesOpen,HeroPreview))return;
    HeroPreview=DzTree::Next(P,HeroSelection,AttributesOpen);
    TrainHero();
}

// Disposable standalone review world only. Exercise the real capsule and
// ability input handler in clear space, then test growth under a solid roof.
bool ASurvivalCharacter::CheckRaceMechanics()
{
    namespace A=SurvivalAvatar;
    auto* Capsule=GetCapsuleComponent();
    SetActorLocation(GetActorLocation()+FVector(0,0,5000),false,nullptr,ETeleportType::TeleportPhysics);
    const double FloorZ=GetActorLocation().Z-Capsule->GetScaledCapsuleHalfHeight();
    bStartingStyle=false;bInventoryOpen=false;StyleRow=-1;
    for(int RaceId=0;RaceId<4;++RaceId){
        Appearance.Set(A::Race,RaceId);
        for(int Step:{0,5,10}){
            Appearance.Set(A::Height,Step);
            if(!CommitRace() || FMath::Abs(2.*Capsule->GetScaledCapsuleHalfHeight()-Appearance.Cm())>.01 ||
               FMath::Abs(GetActorLocation().Z-Capsule->GetScaledCapsuleHalfHeight()-FloorZ)>.01)return false;
        }
        RacePower.ready=0.;
        Vitals->Vitals.Health=50.f;Vitals->Vitals.Stamina=20.f;
        ActivateRacePower();
        const auto Bonus=ActiveTraits();
        if(RacePower.ready<=GetWorld()->GetTimeSeconds())return false;
        ActivateRacePower();
        if(RaceId==0 && Vitals->Vitals.Health!=75.f)return false;
        if(RaceId==1){
            Vitals->ApplySurvivalDamage(10.f);
            if(FMath::Abs(Vitals->Vitals.Health-45.6f)>.01f)return false;
        }
        if(RaceId==2 && Bonus.pace<1.29f)return false;
        if(RaceId==3 && (Vitals->Vitals.Stamina!=80.f || Bonus.sprintCost!=0.f))return false;
    }
    auto* Roof=GetWorld()->SpawnActor<AActor>();
    if(!Roof)return false;
    auto* Slab=NewObject<UBoxComponent>(Roof);
    Roof->SetRootComponent(Slab);
    Slab->InitBoxExtent(FVector(200,200,5));
    Slab->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Slab->SetCollisionResponseToAllChannels(ECR_Block);
    Slab->SetWorldLocation(FVector(GetActorLocation().X,GetActorLocation().Y,FloorZ+160.));
    Slab->RegisterComponent();
    Appearance.Set(A::Race,1);
    const bool Rejected=!CommitRace() && FMath::Abs(Capsule->GetScaledCapsuleHalfHeight()-70.f)<.01f &&
        RacePower.kind==A::Ancestry::Gnome;
    Roof->Destroy();
    UE_LOG(LogTemp,Display,TEXT("RaceReview capsule heights, feet, powers and ceiling %s"),Rejected?TEXT("PASS"):TEXT("FAIL"));
    return Rejected;
}

// Opt-in standalone check uses the same pointer path as a player. DZCheck suppresses config writes.
void ASurvivalCharacter::ReviewCreator()
{
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC || !bStyleStarted)return;
    const int32 T=++CreatorFrame;
    if(FParse::Param(FCommandLine::Get(),TEXT("DZRaceMovie"))){
        namespace A=SurvivalAvatar;
        const int Frame=T-24;
        if(Frame<0)return;
        if(Frame>=480){
            UE_LOG(LogTemp,Display,TEXT("RaceMovie complete"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        const int Shot=Frame/60,Local=Frame%60;
        const bool CompareForms=FParse::Param(FCommandLine::Get(),TEXT("DZCompareForms"));
        if(Local==0){
            constexpr int Cuts[]={4,1,1,6,5,1,6,1};
            constexpr int Beards[]={0,2,0,2,0,0,0,4};
            Appearance=A::Profile{};
            Appearance.Set(A::Race,Shot/2);
            Appearance.Set(A::Body,Shot%2);
            Appearance.Set(A::Hair,Cuts[Shot]);
            Appearance.Set(A::Beard,Beards[Shot]);
            Appearance.Set(A::Dye,Shot/2==2?4:Shot/2==3?2:1);
            Appearance.Set(A::Eyes,Shot/2);
            Appearance.Set(A::Tunic,Shot/2);
            if(CompareForms){
                Appearance.Set(A::Hair,1);
                Appearance.Set(A::Beard,0);
                Appearance.Set(A::Dye,1);
                Appearance.Set(A::Eyes,1);
                Appearance.Set(A::Tunic,0);
            }
            StyleRow=A::Race;
            bPortrait=true;
            StyleHistory.begin(Appearance);
            RefreshPreview();
        }
        if(!IsValid(Preview))return;
        if(CompareForms && Local==40){bPortrait=false;RefreshPreview();}
        if(CompareForms){
            const double Yaw=Local<40?86.*(.5-.5*FMath::Cos(3.14159265*Local/39.)):
                36.*(.5-.5*FMath::Cos(3.14159265*(Local-40)/19.));
            Preview->SetReviewAngle(Yaw);
        }else Preview->SetReviewAngle(63.*(.5-.5*FMath::Cos(6.28318530718*Local/59.))*(Shot%2?-1.:1.));
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Face-%04d.png"),Frame),false,false);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("DZPortraitMovie"))){
        namespace A=SurvivalAvatar;
        const int32 Frame=T-24;
        if(Frame<0)return;
        const int32 Shot=Frame/60;
        const int32 Local=Frame%60;
        if(Shot>=10){
            UE_LOG(LogTemp,Display,TEXT("PortraitMovie complete"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        if(Local==0){
            static const int32 Cuts[]={4,4,4,5,6,6,1,6,5,5};
            static const int32 Beards[]={0,0,0,0,0,2,3,4,1,1};
            static const int32 Rows[]={A::Height,A::Eyes,A::Hair,A::Hair,A::Dye,A::Eyes,A::Beard,A::Beard,A::Beard,A::Chest};
            Appearance=A::Profile{};
            Appearance.Set(A::Body,Shot>=5?1:0);
            Appearance.Set(A::Skin,Shot>=5?3:2);
            Appearance.Set(A::Hair,Cuts[Shot]);
            Appearance.Set(A::Dye,Shot<3?2:Shot<5?3:1);
            Appearance.Set(A::Beard,Beards[Shot]);
            Appearance.Set(A::Tunic,Shot>=5?3:0);
            Appearance.Set(A::Height,Shot>=5?7:4);
            Appearance.Set(A::Build,Shot>=5?6:3);
            Appearance.Set(A::Jaw,Shot>=5?5:3);
            Appearance.Set(A::Eyes,Shot<5?1:3);
            StyleRow=Rows[Shot];
            bPortrait=Shot!=0 && Shot!=9;
            StyleHistory.begin(Appearance);
            RefreshPreview();
        }
        if((Shot==1 || Shot==5) && (Local==20 || Local==40))EditStyle(0,1);
        if(Shot==9 && (Local==18 || Local==32))EditStyle(0,1);
        if(!IsValid(Preview))return;
        const double Arc=Shot==0 || Shot==9?95.:Shot==2 || Shot==3 || Shot==8?148.:Shot==1 || Shot==5?14.:56.;
        Preview->SetReviewAngle(Arc*(.5-.5*FMath::Cos(6.28318530718*Local/59.))*(Shot%2?-1.:1.));
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Face-%04d.png"),Frame),false,false);
        return;
    }
    int32 W=0,H=0;
    PC->GetViewportSize(W,H);
    const double S=FMath::Min3(1.6f,W/1032.f,H/700.f);
    const auto Click=[&](double X,double Y){
        TestPointer=FVector2D((W-1000*S)*.5+X*S,(H-670*S)*.5+Y*S);
        InventoryClick();
        TestPointer=FVector2D(-1,-1);
    };
    const auto ClickStylePage=[&](int Field){
        Click(484.+496.*(SurvivalAvatar::Page(Field)+.5)/SurvivalAvatar::Pages,80);
    };
    if(T==25)Click(909,210);
    if(T==29)ClickStylePage(SurvivalAvatar::Chest);
    if(T==31)Click(903,145);
    if(T==42)ClickStylePage(SurvivalAvatar::Jaw);
    if(T==44)Click(840,470);
    if(T==47)Click(900,145);
    if(T==58)ClickStylePage(SurvivalAvatar::Hair);
    if(T==60)ChooseStyle(SurvivalAvatar::Hair,1);
    if(T==61)Click(805,147);
    if(T==63)Click(847,210);
    if(T==75)Click(810,342);
    if(T==77)Click(278,628);
    if(T==90)Click(925,541);
    if(T==92)Click(523,542);
    if(T==94)Click(633,542);
    if(T==96)Click(520,540);
    if(T==98){
        UE_LOG(LogTemp,Display,TEXT("Creator fields height=%d tunic=%d dye=%d eyes=%d chest=%d"),
            Appearance.Value[SurvivalAvatar::Height],Appearance.Value[SurvivalAvatar::Tunic],Appearance.Value[SurvivalAvatar::Dye],
            Appearance.Value[SurvivalAvatar::Eyes],Appearance.Value[SurvivalAvatar::Chest]);
        const bool Ok=bStartingStyle && Appearance.Value[SurvivalAvatar::Height]==9 &&
            Appearance.Value[SurvivalAvatar::Tunic]==2 && Appearance.Value[SurvivalAvatar::Dye]==3 &&
            Appearance.Value[SurvivalAvatar::Eyes]==3 && Appearance.Value[SurvivalAvatar::Chest]==7 && !bPortrait;
        UE_LOG(LogTemp,Display,TEXT("CreatorReview %s"),Ok?TEXT("PASS"):TEXT("FAIL"));
        if(!Ok || !FParse::Param(FCommandLine::Get(),TEXT("DZAtelier")))FPlatformMisc::RequestExit(false);
    }
    if(T>=100 && FParse::Param(FCommandLine::Get(),TEXT("DZAtelier"))){
        namespace A=SurvivalAvatar;
        if(T==100){ClickStylePage(SurvivalAvatar::EyeSpan);if(IsValid(Preview))Preview->SetReviewAngle(0.);}
        if(T==102)Click(700,478);
        if(T==104)Click(917,145);
        if(T==108)Click(534,28);
        if(T==112)Click(534,28);
        if(T==116)Click(716,28);
        if(T==118)Click(539,540);
        if(T==124)ClickStylePage(SurvivalAvatar::Chest);
        if(T==125)Click(910,406);
        if(T==126)Click(891,473);
        if(T==132){
            Appearance.Set(A::Body,1);Appearance.Set(A::Hair,6);Appearance.Set(A::Beard,2);
            ChooseStyle(A::EyeOpening,5);
            if(IsValid(Preview))Preview->SetReviewAngle(15.);
        }
        if(T==143){
            Appearance.Set(A::Body,0);Appearance.Set(A::Hair,4);Appearance.Set(A::Beard,0);
            Appearance.Set(A::Dye,1);Click(546,478);
            if(IsValid(Preview))Preview->SetReviewAngle(-12.);
        }
        if(T==153){
            Appearance.Set(A::Body,1);Appearance.Set(A::Hair,5);Appearance.Set(A::Beard,4);
            Appearance.Set(A::Dye,2);Click(889,478);
            if(IsValid(Preview))Preview->SetReviewAngle(25.);
        }
        if(T==162){ClickStylePage(SurvivalAvatar::NoseSpan);Click(125,628);}
        if(T==164)Click(722,541);
        if(T==166)Click(515,541);
        if(T==168){
            Appearance.Set(A::Body,0);Appearance.Set(A::Hair,4);Appearance.Set(A::Dye,2);
            Appearance.Set(A::Beard,0);A::facePreset(Appearance,0);
            Click(60,628);Click(807,145);Click(872,212);Click(861,270);
            Click(924,342);Click(875,402);Click(799,474);
        }
        if(T==177)Click(202,628);
        if(T==185)Click(125,628);
        if(T==192){Click(722,541);Click(515,541);}
        const bool Bad=(T==105 && (!bPortrait || Appearance.Value[A::EyeSpan]!=8 || Appearance.Value[A::Jaw]!=6)) ||
            (T==109 && (!ComparingStyle() || PreviewStyle().Value[A::EyeSpan]!=PreviousStyle.Value[A::EyeSpan])) ||
            (T==117 && (ComparingStyle() || Appearance.Value[A::EyeSpan]!=PreviousStyle.Value[A::EyeSpan])) ||
            (T==119 && (Appearance.Value[A::EyeSpan]!=8 || Appearance.Value[A::Jaw]!=6)) ||
            (T==128 && (bPortrait || Appearance.Value[A::NeckWidth]!=7 || Appearance.Value[A::ForearmSize]!=7)) ||
            (T==149 && Appearance.Value[A::EyeOpening]!=6) || (T==159 && Appearance.Value[A::Face]!=6) ||
            (T==165 && (Appearance.Value[A::Face]!=6 || Appearance.Value[A::Dye]!=2 || Appearance.Value[A::Body]!=1)) ||
            (T==167 && Appearance.Value[A::Freckles]!=0) ||
            (T==195 && (!bPortrait || Appearance.Value[A::NoseSpan]!=3 || Appearance.Value[A::LipVolume]!=6 ||
                Appearance.Value[A::BrowArch]!=5 || Appearance.Value[A::Freckles]!=8 ||
                Appearance.Value[A::FlushTone]!=6 || Appearance.Value[A::EyeShade]!=3));
        if(T==197){ClickStylePage(SurvivalAvatar::FaceOval);Click(58,629);}
        if(T==204)Click(923,423);
        if(T==212)Click(131,630);
        if(T==221){
            Appearance.Set(A::Body,1);Appearance.Set(A::Beard,0);Appearance.Set(A::Hair,1);
            Appearance.Set(A::Dye,1);Appearance.Set(A::Freckles,0);
            Click(710,478);Click(61,625);
        }
        if(T==230)Click(132,627);
        const bool OvalFailed=(T==209 && (StyleRow!=A::FaceOval || Appearance.Value[A::FaceOval]!=8)) ||
            (T==236 && Appearance.Value[A::FaceOval]!=3);
        if(T==241 || T==253){
            Appearance=A::Profile{};
            Appearance.Set(A::Body,T==241?0:1);
            Appearance.Set(A::Hair,T==241?5:6);
            Appearance.Set(A::Skin,T==241?3:4);
            Appearance.Set(A::Dye,0);
            Appearance.Set(A::Eyes,0);
            ChooseStyle(A::EyeOpening,4);
            Click(T==241?60:131,629);
        }
        if(T==262){
            ClickStylePage(A::EyeTilt);
            Click(923,145);Click(724,210);Click(872,275);Click(799,340);
        }
        if(T==264)Click(520,540);
        const bool ShapeFailed=(T==263 && (!bPortrait || StyleRow!=A::ChinLength ||
            Appearance.Value[A::EyeTilt]!=8 || Appearance.Value[A::NoseTipLift]!=0 ||
            Appearance.Value[A::LipCorners]!=6 || Appearance.Value[A::ChinLength]!=3)) ||
            (T==265 && (Appearance.Value[A::ChinLength]!=4 || Appearance.Value[A::LipCorners]!=6));
        if(T==266){
            Appearance=A::Profile{};
            Appearance.Set(A::Hair,1);
            StyleHistory.begin(Appearance);
            ClickStylePage(A::Body);
            Click(60,628);
        }
        if(T==268 || T==280 || T==292)Click(960,254);
        if(T==269)Click(391,628);
        if(T==299)Click(391,628);
        if(T==307)Click(520,540);
        if(T==310){
            Click(960,144);
            Click(391,628);
            Click(125,628);
        }
        if(T==320)Click(690,254);
        if(T==330){Click(960,254);Click(960,254);}
        const bool RaceFailed=(T==274 && Appearance.Kind()!=A::Ancestry::Orc) ||
            (T==286 && Appearance.Kind()!=A::Ancestry::Elf) ||
            (T==298 && Appearance.Kind()!=A::Ancestry::Gnome) ||
            (T==309 && Appearance.Kind()!=A::Ancestry::Elf) ||
            (T==336 && (Appearance.Kind()!=A::Ancestry::Gnome || !Appearance.Value[A::Body]));
        const bool MechanicsFailed=T==340 && !CheckRaceMechanics();
        if(Bad || OvalFailed || ShapeFailed || RaceFailed || T==340){
            UE_LOG(LogTemp,Display,TEXT("AtelierReview %s frame %d"),(Bad || OvalFailed || ShapeFailed || RaceFailed || MechanicsFailed)?TEXT("FAIL"):TEXT("PASS"),T);
            FPlatformMisc::RequestExit(false);
        }
    }
    if(T==27 || T==38 || T==54 || T==70 || T==84 || T==105 || T==109 || T==119 || T==128 || T==139 || T==149 || T==159 || T==163 || T==174 || T==182 || T==190 || T==202 || T==210 || T==218 || T==228 || T==237 || T==249 || T==261 || T==263 || T==274 || T==286 || T==298 || T==305 || T==316 || T==326 || T==336)
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Creator-%d.png"),T),false,false);
}

// Standalone review only. Use the normal input and movement path so that the
// stride is driven by actual acceleration, ground speed and braking.
void ASurvivalCharacter::CheckMotion()
{
    if(!bStyleStarted || !Controller)return;
    const int32 T=++MotionFrame;
    if(T==8)EnterWorld();
    if(T==15){
        EquipHands();
        WalkDemo=true;
        SideView=true;
        Appearance.Set(SurvivalAvatar::Hair,4);
        Appearance.Set(SurvivalAvatar::Dye,2);
        UpdateCameraZoom(GetWorld()->GetDeltaSeconds());
    }
    if(GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("DZMassQA"))){
        int32 MassClass=0;
        FParse::Value(FCommandLine::Get(),TEXT("DZMassClass="),MassClass);
        if(!Inventory || MassClass<0 || MassClass>2){FPlatformMisc::RequestExit(false);return;}
        if(T==15){
            constexpr int32 Regions[]={1,5,9},Cuts[]={1,2,4};
            Inventory->Outfit.ArmourCut=Cuts[MassClass];
            for(int32 I=0;I<6;++I){
                const auto Id=SurvivalInventory::RegionalPart(Regions[MassClass],MassClass,I);
                if(Inventory->Model.Add(Id,1)!=1)break;
                for(int32 N=0;N<SurvivalInventory::Slots;++N)
                    if(Inventory->GetSlot(N).Type==Id && Inventory->EquipTo(N,I))break;
            }
        }
        if(T==94)StartSprint();
        if(T==184)StopSprint();
        if(T>=32 && T<184)MoveForward(T<94?.41f:1.f);
        if(T==136)TryJump();
        if(T==141)StopJumping();
        if(T>=25 && T<220){
            UE_LOG(LogTemp,Display,TEXT("MassQA t=%d grams=%d speed=%.1f cycle=%.1f air=%d land=%.2f"),
                T,Inventory->ArmourGrams(),GetVelocity().Size2D(),FigureMotion.cycle,
                int(GetCharacterMovement()->IsFalling()),FigureMotion.landingDepth());
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Weight-%04d.png"),T),false,false);
        }
        if(T>=220)FPlatformMisc::RequestExit(false);
        return;
    }
    if(GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("DZHarnessQA"))){
        if(T<15)return;
        if(T==15)Controller->SetControlRotation(FRotator(0,148.,0));
        const bool RegionalReview=FParse::Param(FCommandLine::Get(),TEXT("DZBiomeKits"));
        const bool StyleReview=FParse::Param(FCommandLine::Get(),TEXT("DZStyleKits"));
        const bool SmithReview=FParse::Param(FCommandLine::Get(),TEXT("DZSmithQA"));
        if(T>=(SmithReview?735:StyleReview?615:RegionalReview?1215:375)){FPlatformMisc::RequestExit(false);return;}
        const int32 ReviewSet=(T-15)/120,ReviewFrame=(T-15)%120;
        const int32 SmithOffset=SmithReview && FParse::Param(FCommandLine::Get(),TEXT("DZSecondSmith"))?6:0;
        const auto ReviewItem=[&](int32 SetIndex,int32 SlotId){
            if(SmithReview)return SurvivalInventory::HistoricalPart(SmithOffset+SetIndex,SlotId);
            if(StyleReview){
                constexpr int32 RankIds[]={6,1,5,2,9};
                constexpr int32 Classes[]={1,0,1,2,2};
                return SurvivalInventory::RegionalPart(RankIds[SetIndex],Classes[SetIndex],SlotId);
            }
            return RegionalReview?SurvivalInventory::RegionalPart(SetIndex,SetIndex==9?2:SetIndex%3,SlotId):
                SurvivalInventory::HarnessAt(SetIndex,SlotId);
        };
        if(StyleReview && ReviewFrame==0){
            Inventory->Outfit.ArmourCut=ReviewSet;
            UE_LOG(LogTemp,Display,TEXT("StyleQA cut=%d"),Inventory->ArmourCutIndex());
        }
        if(RegionalReview && ReviewSet==9){
            Inventory->Outfit.Fabric=ReviewFrame>=80?6:ReviewFrame>=43?7:0;
            Inventory->Outfit.Trim=ReviewFrame>=80?3:ReviewFrame>=43?8:0;
        }
        if(ReviewFrame==0){
            int32 EquippedParts=0;
            for(int32 PartId=0;PartId<6;++PartId){
                const auto PieceId=ReviewItem(ReviewSet,PartId);
                if(Inventory->Model.Add(PieceId,1)!=1)continue;
                for(int32 I=0;I<SurvivalInventory::Slots;++I){
                    if(Inventory->GetSlot(I).Type==PieceId && Inventory->EquipTo(I,PartId)){
                        ++EquippedParts;
                        break;
                    }
                }
                // Remove the previous test sample after a successful swap.
                if(ReviewSet>0)for(int32 I=0;I<SurvivalInventory::Slots;++I)
                    if(Inventory->GetSlot(I).Type==ReviewItem(ReviewSet-1,PartId))
                        Inventory->RemoveItem(I,1);
            }
            if(SmithReview)UE_LOG(LogTemp,Display,TEXT("SmithQA suit=%d grams=%d guard=%d"),ReviewSet+SmithOffset,Inventory->ArmourGrams(),Inventory->ArmourGuard());
            if(RegionalReview)UE_LOG(LogTemp,Display,TEXT("BiomeKit rank=%d guard=%d"),ReviewSet,Inventory->ArmourGuard());
            UE_LOG(LogTemp,Display,TEXT("HarnessQA tier=%d equipped=%d"),ReviewSet,EquippedParts);
        }
        if(ReviewFrame>=36 && ReviewFrame<86)MoveForward(SmithReview?.11f:StyleReview?.17f:.42f);
        if(ReviewFrame>=5)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Kit-%d-%03d.png"),ReviewSet,ReviewFrame),false,false);
        return;
    }
    if(T==160)StartSprint();
    if(T==250)StopSprint();
    if(T>=40 && T<276)MoveForward(T<125?.41f:1.f);
    if(T==90 || T==183)TryJump();
    if(T==94 || T==187)StopJumping();
    if(T==309)StartCrouch();
    if(T>=340 && T<423)MoveForward(.8f);
    if(T==456)StopCrouch();
    if(T>=30 && T<505){
        if(T%3==0)UE_LOG(LogTemp,Display,TEXT("PoseQA t=%d vz=%.1f air=%d low=%d bend=%.2f land=%.2f"),
            T,GetVelocity().Z,int(GetCharacterMovement()->IsFalling()),int(bIsCrouched),
            FigureMotion.crouch,FigureMotion.compression());
        if(T%15==0)UE_LOG(LogTemp,Display,TEXT("MotionQA t=%d speed=%.1f cycle=%.1f phase=%.3f"),
            T,GetVelocity().Size2D(),FigureMotion.cycle,FigureMotion.phase);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Motion-%04d.png"),T),false,false);
    }
    if(T==510)FPlatformMisc::RequestExit(false);
}
