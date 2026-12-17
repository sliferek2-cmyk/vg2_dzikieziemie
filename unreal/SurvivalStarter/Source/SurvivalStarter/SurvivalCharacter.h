#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SurvivalCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class USurvivalVitalsComponent;

/** Third-person player with movement, stamina-aware sprinting and ray-based item interaction. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    /** Creates camera, spring arm, and vital component. */
    ASurvivalCharacter();

    /** Configures key bindings. */
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    /** Keeps actual movement speed consistent with the energy state. */
    virtual void Tick(float DeltaSeconds) override;

    /** Current survival resources (accessible to native HUD and Blueprints). */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Survival")
    TObjectPtr<USurvivalVitalsComponent> Vitals;

private:
    /** Moves on the camera's forward plane. */
    void MoveForward(float Value);

    /** Moves on the camera's right plane. */
    void MoveRight(float Value);

    /** Adjusts the requested camera distance using the mouse wheel. */
    void ZoomCamera(float Value);

    /** Smoothly moves the spring arm toward the requested distance. */
    void UpdateCameraZoom(float DeltaSeconds);

    /** Desired arm length, initialized from the actual camera at construction. */
    float TargetCameraDistance = 340.f;

    /** Maximum collection distance from the character, independent of zoom. */
    static constexpr float InteractionReach = 150.f;

    /** Activates requested sprint input. */
    void StartSprint();

    /** Deactivates requested sprint input. */
    void StopSprint();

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
