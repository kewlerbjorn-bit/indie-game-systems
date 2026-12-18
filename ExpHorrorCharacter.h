
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ExpHorrorCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class USceneComponent;
class USkeletalMeshComponent;
class USoundBase;
class UAudioComponent;

class UHorrorInteractionComponent;
class UHorrorInteractionWidget;
class UHorrorGameOverComponent;
class UDreadboundCaptureCoordinator;
class UHorrorMobileControlsWidget;
class UHorrorPlayerHUDWidget;
class AHorrorHidingSpot;

struct FInputActionValue;

UCLASS()
class EXPHORROR_API AExpHorrorCharacter : public ACharacter
{
    GENERATED_BODY()

    friend class UHorrorSaveSubsystem;

public:

    AExpHorrorCharacter();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void PostInitializeComponents() override;
    virtual void PawnClientRestart() override;

    // INPUT

    UFUNCTION(BlueprintCallable, Category = "Input")
    virtual void DoAim(float Yaw, float Pitch);

    UFUNCTION(BlueprintCallable, Category = "Input")
    virtual void DoMove(float Right, float Forward);

    UFUNCTION(BlueprintCallable, Category = "Input")
    virtual void DoJumpStart();

    UFUNCTION(BlueprintCallable, Category = "Input")
    virtual void DoJumpEnd();

    UFUNCTION(BlueprintCallable, Category = "Input")
    virtual void DoInteract();

    // CROUCH

    UFUNCTION(BlueprintCallable, Category = "Horror|Crouch")
    void ToggleCrouch();

    UFUNCTION(BlueprintCallable, Category = "Horror|Crouch")
    void StartCrouching();

    UFUNCTION(BlueprintCallable, Category = "Horror|Crouch")
    void StopCrouching();

    UFUNCTION(BlueprintPure, Category = "Horror|Crouch")
    bool IsPlayerCrouched() const
    {
        return IsCrouched();
    }

    // MOBILE CONTROLS

    UFUNCTION(BlueprintCallable, Category = "Mobile Controls")
    void SetMobileControlsActive(bool bActive);

    // PLAYER HUD

    UFUNCTION(BlueprintCallable, Category = "DREADBOUND|HUD")
    void SetPlayerHUDVisible(bool bVisible);

    // HIDE HUD DURING DEATH CINEMATIC

    UFUNCTION(BlueprintCallable, Category = "DREADBOUND|HUD")
    void HideDeathHUD();

    // CAPTURE

    UFUNCTION(BlueprintCallable, Category = "Horror|Capture")
    bool TryBeginCapture(AActor* Captor = nullptr);

    UFUNCTION(BlueprintPure, Category = "Horror|Capture")
    bool IsCaptured() const
    {
        return bIsCaptured;
    }

    UFUNCTION(BlueprintPure, Category = "Horror|Capture")
    bool CanBeCapturedNow() const;

    void ResetForNewDay();

    // HIDING

    UFUNCTION(BlueprintCallable, Category = "Horror|Hiding")
    bool TryEnterHiding(AHorrorHidingSpot* Spot);

    UFUNCTION(BlueprintCallable, Category = "Horror|Hiding")
    void LeaveHiding(bool bDiscovered = false);

    UFUNCTION(BlueprintPure, Category = "Horror|Hiding")
    bool IsHiding() const
    {
        return bIsHiding;
    }

    // COMPONENT GETTERS

    UHorrorInteractionComponent* GetHorrorInteractionComponent() const
    {
        return HorrorInteractionComponent;
    }

    UHorrorGameOverComponent* GetHorrorGameOverComponent() const;
    UDreadboundCaptureCoordinator* GetCaptureDirector() const;
    void NotifyCaptureStarted();

    UCameraComponent* GetFirstPersonCameraComponent() const
    {
        return FirstPersonCameraComponent;
    }

    USkeletalMeshComponent* GetFirstPersonMesh() const
    {
        return FirstPersonMesh;
    }

protected:

    virtual void SetupPlayerInputComponent(
        UInputComponent* PlayerInputComponent) override;

    virtual void EndPlay(
        const EEndPlayReason::Type EndPlayReason) override;

    void MoveInput(const FInputActionValue& Value);
    void LookInput(const FInputActionValue& Value);

    // FIRST PERSON

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "First Person")
    TObjectPtr<USkeletalMeshComponent> FirstPersonMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "First Person")
    TObjectPtr<UCameraComponent> FirstPersonCameraComponent;

    // INPUT ACTIONS

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> JumpAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> MoveAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> LookAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> MouseLookAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> InteractAction;

    // MOBILE CONTROLS

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mobile Controls")
    TSubclassOf<UHorrorMobileControlsWidget> MobileControlsWidgetClass;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mobile Controls")
    bool bShowMobileControlsOnDesktop = false;

    // PLAYER HUD

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DREADBOUND|HUD")
    TSubclassOf<UHorrorPlayerHUDWidget> PlayerHUDWidgetClass;

    // HORROR COMPONENTS

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Horror")
    TObjectPtr<UHorrorInteractionComponent> HorrorInteractionComponent;

    UPROPERTY(
        Transient,
        VisibleInstanceOnly,
        BlueprintReadOnly,
        Category = "Horror")
    TObjectPtr<UHorrorGameOverComponent> HorrorGameOverComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Horror|Capture")
    TObjectPtr<UDreadboundCaptureCoordinator> CaptureDirector;

    // CROUCH SETTINGS

    UPROPERTY(
        EditAnywhere,
        BlueprintReadWrite,
        Category = "Horror|Crouch",
        meta = (ClampMin = "0.0"))
    float CrouchCameraDrop = 35.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadWrite,
        Category = "Horror|Crouch",
        meta = (ClampMin = "0.1"))
    float CrouchCameraInterpSpeed = 8.0f;

    // HIDING SETTINGS

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Horror|Hiding",
        meta = (ClampMin = "50.0"))
    float MaxHidingEnterDistance = 300.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Horror|Hiding|Camera",
        meta = (ClampMin = "0.0", ClampMax = "180.0"))
    float HidingYawLimit = 65.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Horror|Hiding|Camera",
        meta = (ClampMin = "0.0", ClampMax = "89.0"))
    float HidingPitchLimit = 45.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Horror|Hiding",
        meta = (ClampMin = "0.0"))
    float RehideCooldown = 0.8f;

    // HEAD BOB

    UPROPERTY(
        EditAnywhere,
        BlueprintReadWrite,
        Category = "Horror|Head Bob",
        meta = (ClampMin = "0.0"))
    float HeadBobAmplitude = 1.5f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadWrite,
        Category = "Horror|Head Bob",
        meta = (ClampMin = "0.1"))
    float HeadBobFrequency = 8.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadWrite,
        Category = "Horror|Head Bob",
        meta = (ClampMin = "0.1"))
    float HeadBobInterpSpeed = 10.0f;

    // FOOTSTEP AUDIO AND MONSTER HEARING

    UPROPERTY(
        EditAnywhere,
        BlueprintReadWrite,
        Category = "Horror|Footsteps",
        meta = (DisplayName = "Footstep Sound"))
    TObjectPtr<USoundBase> FootstepSound = nullptr;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadWrite,
        Category = "Horror|Footsteps",
        meta = (ClampMin = "0.0", ClampMax = "2.0"))
    float FootstepVolume = 0.8f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadWrite,
        Category = "Horror|Footsteps",
        meta = (ClampMin = "0.1"))
    float FootstepInterval = 0.45f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadWrite,
        Category = "Horror|Footsteps",
        meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float FootstepLoudness = 0.65f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadWrite,
        Category = "Horror|Footsteps",
        meta = (ClampMin = "0.0"))
    float FootstepMaxRange = 1800.0f;

private:

    UHorrorGameOverComponent* FindBlueprintGameOverComponent() const;

    bool IsGameplayInputBlocked() const;
    bool CanStandAt(const FVector& Location) const;

    bool FindSafeExitLocation(
        AHorrorHidingSpot* Spot,
        FVector& OutLocation) const;

    void RestoreNormalCamera();
    AActor* FindFatherMonster() const;

    void StopFootstepAudio();

    UPROPERTY(Transient)
    TObjectPtr<UHorrorMobileControlsWidget> MobileControlsWidget;

    UPROPERTY(Transient)
    TObjectPtr<UHorrorPlayerHUDWidget> PlayerHUDWidget;

    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> ActiveFootstepAudio = nullptr;

    bool bIsCaptured = false;
    bool bIsHiding = false;
    bool bCameraSaved = false;
    bool bSavedMovementTickEnabled = true;
    bool bMobileControlsActive = true;

    bool bPlayerHUDVisible = true;

    UPROPERTY()
    TObjectPtr<AHorrorHidingSpot> CurrentHidingSpot = nullptr;

    float HidingFacingYaw = 0.0f;
    double HidingAllowedAfter = 0.0;

    FVector SavedEntryLocation = FVector::ZeroVector;

    ECollisionEnabled::Type SavedCapsuleCollision =
        ECollisionEnabled::QueryAndPhysics;

    TWeakObjectPtr<USceneComponent> SavedCameraParent;

    FName SavedCameraSocket = NAME_None;

    FTransform SavedCameraRelativeTransform = FTransform::Identity;

    // RUNTIME STATE

    FVector HeadBobBaseLocation = FVector::ZeroVector;
    float HeadBobTime = 0.0f;
    float FootstepTimer = 0.0f;

    float CurrentCrouchCameraOffset = 0.0f;
};
