#include "SurvivalCharacter.h"
#include "SurvivalCameraZoom.h"
#include "SurvivalVitalsComponent.h"
#include "SurvivalResourceActor.h"
#include "SurvivalInventoryComponent.h"
#include "SurvivalHUD.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

/** Creates the player, camera and survival component. */
ASurvivalCharacter::ASurvivalCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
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
    GetCharacterMovement()->MaxWalkSpeed = 360.f;
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;
}

/** Initializes deterministic starter items for the current play session. */
void ASurvivalCharacter::BeginPlay()
{
    Super::BeginPlay();
    if(Inventory) {
        Inventory->AddItem(ESurvivalItem::Food,2);
        Inventory->AddItem(ESurvivalItem::Water,2);
        Inventory->SetNotice(TEXT("I - open backpack"));
    }
}

/** Registers movement, mouse, sprint, and interaction bindings. */
void ASurvivalCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &ASurvivalCharacter::MoveForward);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &ASurvivalCharacter::MoveRight);
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &ASurvivalCharacter::LookYaw);
    PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &ASurvivalCharacter::LookPitch);
    PlayerInputComponent->BindAxis(TEXT("CameraZoom"), this, &ASurvivalCharacter::ZoomCamera);
    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &ASurvivalCharacter::StartSprint);
    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &ASurvivalCharacter::StopSprint);
    PlayerInputComponent->BindAction(TEXT("Interact"), IE_Pressed, this, &ASurvivalCharacter::Interact);
    PlayerInputComponent->BindAction(TEXT("Jump"), IE_Pressed, this, &ASurvivalCharacter::TryJump);
    PlayerInputComponent->BindAction(TEXT("Jump"), IE_Released, this, &ACharacter::StopJumping);
    PlayerInputComponent->BindAction(TEXT("Inventory"), IE_Pressed, this, &ASurvivalCharacter::ToggleInventory);
    PlayerInputComponent->BindAction(TEXT("InventoryLeft"), IE_Pressed, this, &ASurvivalCharacter::SelectLeft);
    PlayerInputComponent->BindAction(TEXT("InventoryRight"), IE_Pressed, this, &ASurvivalCharacter::SelectRight);
    PlayerInputComponent->BindAction(TEXT("InventoryUp"), IE_Pressed, this, &ASurvivalCharacter::SelectUp);
    PlayerInputComponent->BindAction(TEXT("InventoryDown"), IE_Pressed, this, &ASurvivalCharacter::SelectDown);
    PlayerInputComponent->BindAction(TEXT("Slot1"), IE_Pressed, this, &ASurvivalCharacter::SelectOne);
    PlayerInputComponent->BindAction(TEXT("Slot2"), IE_Pressed, this, &ASurvivalCharacter::SelectTwo);
    PlayerInputComponent->BindAction(TEXT("Slot3"), IE_Pressed, this, &ASurvivalCharacter::SelectThree);
    PlayerInputComponent->BindAction(TEXT("Slot4"), IE_Pressed, this, &ASurvivalCharacter::SelectFour);
    PlayerInputComponent->BindAction(TEXT("UseItem"), IE_Pressed, this, &ASurvivalCharacter::UseSelected);
    PlayerInputComponent->BindAction(TEXT("DropItem"), IE_Pressed, this, &ASurvivalCharacter::DropOne);
    PlayerInputComponent->BindAction(TEXT("DropStack"), IE_Pressed, this, &ASurvivalCharacter::DropStack);
    PlayerInputComponent->BindAction(TEXT("MoveItem"), IE_Pressed, this, &ASurvivalCharacter::MarkOrMove);
    PlayerInputComponent->BindAction(TEXT("SplitItem"), IE_Pressed, this, &ASurvivalCharacter::SplitSelected);
    PlayerInputComponent->BindAction(TEXT("InventoryClick"), IE_Pressed, this, &ASurvivalCharacter::InventoryClick);
}

/** Applies sprint movement speed only if the energy system permits it. */
void ASurvivalCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    UpdateCameraZoom(DeltaSeconds);
    const bool bActiveSprint = !bInventoryOpen && bSprintHeld && Vitals && Vitals->CanSprint() && GetVelocity().SizeSquared2D() > 25.f;
    if (Vitals) Vitals->SetWantsSprint(bActiveSprint);
    GetCharacterMovement()->MaxWalkSpeed = bActiveSprint ? 600.f : 360.f;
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
    if (!Controller || FMath::IsNearlyZero(Value)) return;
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
        CameraBoom->TargetArmLength = SurvivalCameraZoom::Advance(CameraBoom->TargetArmLength, TargetCameraDistance, DeltaSeconds);
    }
}

/** Remembers that sprinting is requested by the player. */
void ASurvivalCharacter::StartSprint() { if(!bInventoryOpen) bSprintHeld = true; }

/** Resets sprint input when its key is released. */
void ASurvivalCharacter::StopSprint() { bSprintHeld = false; }

/** Traces a short range from the camera and collects a targeted resource. */
void ASurvivalCharacter::Interact()
{
    if (bInventoryOpen || !GetWorld() || !FollowCamera || !Inventory) return;
    const FVector Origin = FollowCamera->GetComponentLocation();
    // Extend the ray by the actual camera offset, but enforce character reach below.
    const FVector End = Origin + FollowCamera->GetForwardVector() * (FVector::Dist(Origin, GetActorLocation()) + InteractionReach);
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(SurvivalInteraction), false, this);
    if (GetWorld()->LineTraceSingleByChannel(Hit, Origin, End, ECC_Visibility, Params))
    {
        if (FVector::DistSquared(Hit.ImpactPoint, GetActorLocation()) > FMath::Square(InteractionReach)) return;
        if (ASurvivalResourceActor* Resource = Cast<ASurvivalResourceActor>(Hit.GetActor()))
        {
            Resource->Collect(Inventory);
        }
    }
}

/** Switches input focus and mouse visibility for backpack navigation. */
void ASurvivalCharacter::ToggleInventory()
{
    bInventoryOpen=!bInventoryOpen;
    bSprintHeld=false;
    StopJumping();
    if(bInventoryOpen) GetCharacterMovement()->StopMovementImmediately();
    if(auto* PC=Cast<APlayerController>(Controller)) {
        PC->bShowMouseCursor=bInventoryOpen;
        if(bInventoryOpen) { FInputModeGameAndUI Mode; Mode.SetHideCursorDuringCapture(false); Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock); PC->SetInputMode(Mode); }
        else { PC->SetInputMode(FInputModeGameOnly()); MarkedSlot=-1; if(SelectedSlot>=4) SelectedSlot=0; }
    }
}

/** Selects valid indices only. */
void ASurvivalCharacter::SelectSlot(int32 Index) { if(Index>=0 && Index<SurvivalInventory::Slots) SelectedSlot=Index; }
/** Navigation wraps across grid slots while the panel is open. */
void ASurvivalCharacter::SelectLeft() { if(bInventoryOpen) SelectSlot((SelectedSlot+11)%12); }
/** Moves the grid selection right. */
void ASurvivalCharacter::SelectRight() { if(bInventoryOpen) SelectSlot((SelectedSlot+1)%12); }
/** Moves the grid selection up by one row. */
void ASurvivalCharacter::SelectUp() { if(bInventoryOpen) SelectSlot((SelectedSlot+8)%12); }
/** Moves the grid selection down by one row. */
void ASurvivalCharacter::SelectDown() { if(bInventoryOpen) SelectSlot((SelectedSlot+4)%12); }
/** Quick slot one. */
void ASurvivalCharacter::SelectOne() { SelectSlot(0); }
/** Quick slot two. */
void ASurvivalCharacter::SelectTwo() { SelectSlot(1); }
/** Quick slot three. */
void ASurvivalCharacter::SelectThree() { SelectSlot(2); }
/** Quick slot four. */
void ASurvivalCharacter::SelectFour() { SelectSlot(3); }

/** Uses the selected consumable, including from the quick bar. */
void ASurvivalCharacter::UseSelected() { if(Inventory) Inventory->UseItem(SelectedSlot,Vitals); }
/** Drops a single unit. */
void ASurvivalCharacter::DropOne() { if(bInventoryOpen) DropSelected(false); }
/** Drops the entire selected stack. */
void ASurvivalCharacter::DropStack() { if(bInventoryOpen) DropSelected(true); }

/** Finds floor ahead, creates the exact pickup, then removes the stack quantity. */
void ASurvivalCharacter::DropSelected(bool bWholeStack)
{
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
    if(!Inventory->RemoveItem(SelectedSlot,Quantity)) { Pickup->Destroy(); return; }
    Inventory->SetNotice(FString::Printf(TEXT("Dropped %d x %s"),Quantity,*USurvivalInventoryComponent::ItemName(Pickup->ItemType)));
}

/** First press marks a stack; second moves it or cancels the mark. */
void ASurvivalCharacter::MarkOrMove()
{
    if(!bInventoryOpen || !Inventory) return;
    if(MarkedSlot<0) {
        if(Inventory->GetSlot(SelectedSlot).Count>0) { MarkedSlot=SelectedSlot; Inventory->SetNotice(TEXT("Choose destination and press M")); }
    } else {
        if(MarkedSlot!=SelectedSlot) Inventory->MoveItem(MarkedSlot,SelectedSlot);
        else Inventory->SetNotice(TEXT("Move cancelled"));
        MarkedSlot=-1;
    }
}

/** Selects a visible inventory cell by clicking on the Canvas HUD. */
void ASurvivalCharacter::InventoryClick()
{
    if(!bInventoryOpen) return;
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC) return;
    auto* HUD=Cast<ASurvivalHUD>(PC->GetHUD());
    float X=0.f,Y=0.f;
    if(HUD && PC->GetMousePosition(X,Y)) SelectSlot(HUD->InventorySlotAt(X,Y));
}
/** Avoids turning the world camera while selecting items. */
void ASurvivalCharacter::LookYaw(float Value) { if(!bInventoryOpen) AddControllerYawInput(Value); }
/** Avoids tilting the world camera while selecting items. */
void ASurvivalCharacter::LookPitch(float Value) { if(!bInventoryOpen) AddControllerPitchInput(Value); }
/** Avoids jumping while the backpack is open. */
void ASurvivalCharacter::TryJump() { if(!bInventoryOpen) Jump(); }

/** Splits a selected stack while the backpack is open. */
void ASurvivalCharacter::SplitSelected() { if(bInventoryOpen && Inventory) Inventory->SplitItem(SelectedSlot); }
