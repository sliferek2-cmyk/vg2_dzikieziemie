#include "SurvivalCharacter.h"
#include "SurvivalCameraZoom.h"
#include "SurvivalVitalsComponent.h"
#include "SurvivalResourceActor.h"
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

/** Registers movement, mouse, sprint, and interaction bindings. */
void ASurvivalCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &ASurvivalCharacter::MoveForward);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &ASurvivalCharacter::MoveRight);
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &APawn::AddControllerYawInput);
    PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &APawn::AddControllerPitchInput);
    PlayerInputComponent->BindAxis(TEXT("CameraZoom"), this, &ASurvivalCharacter::ZoomCamera);
    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &ASurvivalCharacter::StartSprint);
    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &ASurvivalCharacter::StopSprint);
    PlayerInputComponent->BindAction(TEXT("Interact"), IE_Pressed, this, &ASurvivalCharacter::Interact);
    PlayerInputComponent->BindAction(TEXT("Jump"), IE_Pressed, this, &ACharacter::Jump);
    PlayerInputComponent->BindAction(TEXT("Jump"), IE_Released, this, &ACharacter::StopJumping);
}

/** Applies sprint movement speed only if the energy system permits it. */
void ASurvivalCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    UpdateCameraZoom(DeltaSeconds);
    const bool bActiveSprint = bSprintHeld && Vitals && Vitals->CanSprint() && GetVelocity().SizeSquared2D() > 25.f;
    if (Vitals) Vitals->SetWantsSprint(bActiveSprint);
    GetCharacterMovement()->MaxWalkSpeed = bActiveSprint ? 600.f : 360.f;
}

/** Projects camera direction onto the ground for forward movement. */
void ASurvivalCharacter::MoveForward(float Value)
{
    if (!Controller || FMath::IsNearlyZero(Value)) return;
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
void ASurvivalCharacter::StartSprint() { bSprintHeld = true; }

/** Resets sprint input when its key is released. */
void ASurvivalCharacter::StopSprint() { bSprintHeld = false; }

/** Traces a short range from the camera and collects a targeted resource. */
void ASurvivalCharacter::Interact()
{
    if (!GetWorld() || !FollowCamera) return;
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
            Resource->Collect(Vitals);
        }
    }
}
