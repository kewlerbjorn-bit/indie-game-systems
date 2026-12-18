#include "ExpHorrorCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/ActorComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"

#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/World.h"
#include "Engine/EngineTypes.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"

#include "HorrorInteractionComponent.h"
#include "HorrorInteractionWidget.h"
#include "HorrorGameOverComponent.h"
#include "DreadboundCaptureCoordinator.h"
#include "HorrorHidingSpot.h"
#include "HorrorMonster.h"
#include "HorrorMobileControlsWidget.h"
#include "HorrorPlayerHUDWidget.h"
#include "MonsterHearingComponent.h"

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/UserWidget.h"

AExpHorrorCharacter::AExpHorrorCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    GetCapsuleComponent()->InitCapsuleSize(34.0f, 96.0f);

    GetMesh()->SetOwnerNoSee(true);
    GetMesh()->FirstPersonPrimitiveType =
        EFirstPersonPrimitiveType::WorldSpaceRepresentation;

    FirstPersonMesh =
        CreateDefaultSubobject<USkeletalMeshComponent>(
            TEXT("First Person Mesh"));

    FirstPersonMesh->SetupAttachment(GetMesh());
    FirstPersonMesh->SetOnlyOwnerSee(true);
    FirstPersonMesh->FirstPersonPrimitiveType =
        EFirstPersonPrimitiveType::FirstPerson;

    FirstPersonMesh->SetCollisionEnabled(
        ECollisionEnabled::NoCollision);

    FirstPersonCameraComponent =
        CreateDefaultSubobject<UCameraComponent>(
            TEXT("First Person Camera"));

    FirstPersonCameraComponent->SetupAttachment(
        FirstPersonMesh,
        TEXT("head"));

    FirstPersonCameraComponent->SetRelativeLocation(
        FVector(-2.8f, 5.89f, 0.0f));

    FirstPersonCameraComponent->SetRelativeRotation(
        FRotator(0.0f, 90.0f, -90.0f));

    FirstPersonCameraComponent->bUsePawnControlRotation = true;
    FirstPersonCameraComponent->bEnableFirstPersonFieldOfView = true;
    FirstPersonCameraComponent->bEnableFirstPersonScale = true;
    FirstPersonCameraComponent->FirstPersonFieldOfView = 70.0f;
    FirstPersonCameraComponent->FirstPersonScale = 0.6f;

    GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
    GetCharacterMovement()->AirControl = 0.5f;
    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;

    HorrorInteractionComponent =
        CreateDefaultSubobject<UHorrorInteractionComponent>(
            TEXT("Horror Interaction Component"));

    // The old Blueprint component is retained only as a transition bridge.
    HorrorGameOverComponent = nullptr;
    CaptureDirector = CreateDefaultSubobject<UDreadboundCaptureCoordinator>(TEXT("CaptureDirector"));
}

void AExpHorrorCharacter::BeginPlay()
{
    UE_LOG(
        LogTemp,
        Warning,
        TEXT("DREADBOUND DIAGNOSTIC: Character BeginPlay started."));

    Super::BeginPlay();

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("DREADBOUND DIAGNOSTIC: Super::BeginPlay completed."));

    if (FirstPersonCameraComponent)
    {
        HeadBobBaseLocation =
            FirstPersonCameraComponent->GetRelativeLocation();
    }

    HeadBobTime = 0.0f;
    FootstepTimer = 0.0f;
    CurrentCrouchCameraOffset = 0.0f;

    StopFootstepAudio();

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("DREADBOUND DIAGNOSTIC: Character BeginPlay finished."));
}

void AExpHorrorCharacter::StopFootstepAudio()
{
    if (IsValid(ActiveFootstepAudio))
    {
        ActiveFootstepAudio->Stop();
        ActiveFootstepAudio = nullptr;
    }
}

void AExpHorrorCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (!FirstPersonCameraComponent)
    {
        StopFootstepAudio();
        FootstepTimer = 0.0f;
        return;
    }

    UCharacterMovementComponent* Movement =
        GetCharacterMovement();

    const bool bBlocked =
        IsGameplayInputBlocked() || bIsHiding;

    const bool bMovingOnGround =
        !bBlocked
        && Movement
        && Movement->IsMovingOnGround()
        && Movement->Velocity.Size2D() > 15.0f;

    // SMOOTH CROUCH CAMERA + HEAD BOB

    const float TargetCrouchOffset =
        IsCrouched() ? -CrouchCameraDrop : 0.0f;

    CurrentCrouchCameraOffset = FMath::FInterpTo(
        CurrentCrouchCameraOffset,
        TargetCrouchOffset,
        DeltaSeconds,
        CrouchCameraInterpSpeed);

    FVector TargetCameraLocation = HeadBobBaseLocation;

    // Apply crouch movement along WORLD vertical.
    FVector LocalVerticalDirection = FVector::UpVector;
    FVector LocalRightDirection = FVector::RightVector;

    if (USceneComponent* CameraParent =
        FirstPersonCameraComponent->GetAttachParent())
    {
        const FTransform SocketWorldTransform =
            CameraParent->GetSocketTransform(
                FirstPersonCameraComponent->GetAttachSocketName(),
                RTS_World);

        LocalVerticalDirection =
            SocketWorldTransform.InverseTransformVectorNoScale(
                FVector::UpVector).GetSafeNormal();

        // The head socket is rotated, so raw X/Y/Z offsets do not match
        // world directions. Convert the player's right vector as well.
        LocalRightDirection =
            SocketWorldTransform.InverseTransformVectorNoScale(
                GetActorRightVector()).GetSafeNormal();
    }

    TargetCameraLocation +=
        LocalVerticalDirection * CurrentCrouchCameraOffset;

    if (bMovingOnGround)
    {
        const float Speed = Movement->Velocity.Size2D();

        const float SpeedFactor = FMath::Clamp(
            Speed / 300.0f,
            0.35f,
            1.25f);

        HeadBobTime +=
            DeltaSeconds * HeadBobFrequency * SpeedFactor;

        // Vertical bob along WORLD up (the main motion).
        TargetCameraLocation +=
            LocalVerticalDirection
            * FMath::Sin(HeadBobTime)
            * HeadBobAmplitude;

        // Very slight side sway along the player's right.
        TargetCameraLocation +=
            LocalRightDirection
            * FMath::Cos(HeadBobTime * 0.5f)
            * HeadBobAmplitude
            * 0.25f;
    }

    // Do not modify the camera while attached to the hiding capsule.
    if (!bIsHiding)
    {
        const FVector SmoothedLocation = FMath::VInterpTo(
            FirstPersonCameraComponent->GetRelativeLocation(),
            TargetCameraLocation,
            DeltaSeconds,
            HeadBobInterpSpeed);

        FirstPersonCameraComponent->SetRelativeLocation(
            SmoothedLocation);
    }

    // FOOTSTEP AUDIO AND MONSTER HEARING

    if (!bMovingOnGround || !GetWorld())
    {
        StopFootstepAudio();
        FootstepTimer = 0.0f;
        return;
    }

    FootstepTimer += DeltaSeconds;

    const float SafeFootstepInterval =
        FMath::Max(FootstepInterval, 0.1f);

    if (FootstepTimer >= SafeFootstepInterval)
    {
        FootstepTimer = FMath::Fmod(
            FootstepTimer,
            SafeFootstepInterval);

        if (IsValid(FootstepSound))
        {
            StopFootstepAudio();

            ActiveFootstepAudio =
                UGameplayStatics::SpawnSoundAttached(
                    FootstepSound,
                    GetRootComponent(),
                    NAME_None,
                    FVector::ZeroVector,
                    FRotator::ZeroRotator,
                    EAttachLocation::KeepRelativeOffset,
                    true,
                    FootstepVolume,
                    1.0f,
                    0.0f,
                    nullptr,
                    nullptr,
                    true);
        }

        UMonsterHearingComponent::ReportMonsterNoise(
            this,
            GetActorLocation(),
            this,
            FootstepLoudness,
            FootstepMaxRange);
    }
}

void AExpHorrorCharacter::PostInitializeComponents()
{
    Super::PostInitializeComponents();

    HorrorGameOverComponent = FindBlueprintGameOverComponent();


}

UHorrorGameOverComponent*
AExpHorrorCharacter::FindBlueprintGameOverComponent() const
{
    TArray<UHorrorGameOverComponent*> Components;
    GetComponents<UHorrorGameOverComponent>(Components);

    UHorrorGameOverComponent* OnlyBlueprintComponent = nullptr;
    int32 BlueprintComponentCount = 0;

    const FName PreferredName(TEXT("HorrorGameOver"));

    for (UHorrorGameOverComponent* Candidate : Components)
    {
        if (!IsValid(Candidate))
        {
            continue;
        }

        if (Candidate->CreationMethod !=
            EComponentCreationMethod::SimpleConstructionScript)
        {
            continue;
        }

        if (Candidate->GetFName() == PreferredName)
        {
            return Candidate;
        }

        OnlyBlueprintComponent = Candidate;
        ++BlueprintComponentCount;
    }

    return BlueprintComponentCount == 1
        ? OnlyBlueprintComponent
        : nullptr;
}

UHorrorGameOverComponent*
AExpHorrorCharacter::GetHorrorGameOverComponent() const
{
    if (IsValid(HorrorGameOverComponent.Get()))
    {
        return HorrorGameOverComponent.Get();
    }

    return FindBlueprintGameOverComponent();
}

void AExpHorrorCharacter::PawnClientRestart()
{
    Super::PawnClientRestart();

    APlayerController* PC =
        Cast<APlayerController>(GetController());

    if (!PC || !PC->IsLocalController())
    {
        return;
    }

    // PLAYER HUD

    if (PlayerHUDWidgetClass)
    {
        if (!IsValid(PlayerHUDWidget))
        {
            PlayerHUDWidget =
                CreateWidget<UHorrorPlayerHUDWidget>(
                    PC,
                    PlayerHUDWidgetClass);
        }

        if (IsValid(PlayerHUDWidget))
        {
            if (!PlayerHUDWidget->IsInViewport())
            {
                PlayerHUDWidget->AddToPlayerScreen(5);
            }

            PlayerHUDWidget->SetHUDVisible(bPlayerHUDVisible);
        }
        else
        {
            UE_LOG(
                LogTemp,
                Error,
                TEXT("DREADBOUND HUD: Failed to create Player HUD."));
        }
    }
    else
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("DREADBOUND HUD: PlayerHUDWidgetClass is not assigned."));
    }

    // EXISTING MOBILE CONTROLS

    bool bShouldShow = bShowMobileControlsOnDesktop;

#if PLATFORM_ANDROID || PLATFORM_IOS
    bShouldShow = true;
#endif

    if (!bShouldShow || !MobileControlsWidgetClass)
    {
        return;
    }

    if (!IsValid(MobileControlsWidget))
    {
        MobileControlsWidget =
            CreateWidget<UHorrorMobileControlsWidget>(
                PC,
                MobileControlsWidgetClass);
    }

    if (!MobileControlsWidget)
    {
        return;
    }

    if (!MobileControlsWidget->IsInViewport())
    {
        MobileControlsWidget->AddToPlayerScreen(10);
    }

    MobileControlsWidget->SetControlsActive(bMobileControlsActive);

    PC->ActivateTouchInterface(nullptr);

    FInputModeGameAndUI InputMode;
    InputMode.SetLockMouseToViewportBehavior(
        EMouseLockMode::DoNotLock);
    InputMode.SetHideCursorDuringCapture(false);

    PC->SetInputMode(InputMode);

#if PLATFORM_ANDROID || PLATFORM_IOS
    PC->bShowMouseCursor = false;
#else
    PC->bShowMouseCursor = bShowMobileControlsOnDesktop;
#endif
}

void AExpHorrorCharacter::SetMobileControlsActive(bool bActive)
{
    bMobileControlsActive = bActive;

    if (MobileControlsWidget)
    {
        MobileControlsWidget->SetControlsActive(bActive);
    }
}

void AExpHorrorCharacter::SetPlayerHUDVisible(bool bVisible)
{
    bPlayerHUDVisible = bVisible;

    if (IsValid(PlayerHUDWidget))
    {
        PlayerHUDWidget->SetHUDVisible(bVisible);
    }
}

// HIDE HUD DURING DEATH CINEMATIC

void AExpHorrorCharacter::HideDeathHUD()
{
    // Hide stamina bar and stamina button.
    SetPlayerHUDVisible(false);

    // Find the existing interaction display widget.
    TArray<UUserWidget*> FoundWidgets;

    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(
        this,
        FoundWidgets,
        UHorrorInteractionWidget::StaticClass(),
        false
    );

    bool bCrosshairFound = false;

    for (UUserWidget* Widget : FoundWidgets)
    {
        UHorrorInteractionWidget* InteractionWidget =
            Cast<UHorrorInteractionWidget>(Widget);

        if (!IsValid(InteractionWidget))
        {
            continue;
        }

        InteractionWidget->SetCrosshairVisible(false);
        bCrosshairFound = true;
    }

    UE_LOG(
        LogTemp,
        Warning,
        TEXT(
            "DEATH HUD: Stamina bar and button hidden. "
            "Crosshair found: %s"
        ),
        bCrosshairFound ? TEXT("YES") : TEXT("NO")
    );
}

void AExpHorrorCharacter::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
    StopFootstepAudio();

    if (MobileControlsWidget)
    {
        MobileControlsWidget->SetControlsActive(false);
        MobileControlsWidget->RemoveFromParent();
        MobileControlsWidget = nullptr;
    }

    if (IsValid(PlayerHUDWidget))
    {
        PlayerHUDWidget->RemoveFromParent();
        PlayerHUDWidget = nullptr;
    }

    Super::EndPlay(EndPlayReason);
}

UDreadboundCaptureCoordinator* AExpHorrorCharacter::GetCaptureDirector() const
{
    return CaptureDirector.Get();
}

bool AExpHorrorCharacter::IsGameplayInputBlocked() const
{
    const UDreadboundCaptureCoordinator* GameOver = GetCaptureDirector();

    return bIsCaptured
        || (IsValid(GameOver) && GameOver->IsGameOver());
}

void AExpHorrorCharacter::ResetForNewDay()
{
    StopJumping();
    StopFootstepAudio();

    if (IsValid(CurrentHidingSpot))
    {
        CurrentHidingSpot->ClearOccupant(this);
    }

    CurrentHidingSpot = nullptr;

    bIsCaptured = false;
    bIsHiding = false;

    Tags.Remove(TEXT("Hiding"));

    RestoreNormalCamera();

    GetCapsuleComponent()->SetCollisionEnabled(
        ECollisionEnabled::QueryAndPhysics);

    if (UCharacterMovementComponent* Movement =
        GetCharacterMovement())
    {
        Movement->SetComponentTickEnabled(true);
        Movement->StopMovementImmediately();
        Movement->DisableMovement();
    }

    if (GetWorld())
    {
        HidingAllowedAfter =
            GetWorld()->GetTimeSeconds()
            + FMath::Max(RehideCooldown, 0.0f);
    }

    FootstepTimer = 0.0f;
    HeadBobTime = 0.0f;
    CurrentCrouchCameraOffset = 0.0f;

    SetMobileControlsActive(false);
}

void AExpHorrorCharacter::SetupPlayerInputComponent(
    UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    UEnhancedInputComponent* Input =
        Cast<UEnhancedInputComponent>(PlayerInputComponent);

    if (!Input)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("PLAYER: Enhanced Input Component is missing."));

        return;
    }

    if (JumpAction)
    {
        Input->BindAction(
            JumpAction,
            ETriggerEvent::Started,
            this,
            &AExpHorrorCharacter::DoJumpStart);

        Input->BindAction(
            JumpAction,
            ETriggerEvent::Completed,
            this,
            &AExpHorrorCharacter::DoJumpEnd);
    }

    if (MoveAction)
    {
        Input->BindAction(
            MoveAction,
            ETriggerEvent::Triggered,
            this,
            &AExpHorrorCharacter::MoveInput);
    }

    if (LookAction)
    {
        Input->BindAction(
            LookAction,
            ETriggerEvent::Triggered,
            this,
            &AExpHorrorCharacter::LookInput);
    }

    if (MouseLookAction)
    {
        Input->BindAction(
            MouseLookAction,
            ETriggerEvent::Triggered,
            this,
            &AExpHorrorCharacter::LookInput);
    }

    if (InteractAction)
    {
        Input->BindAction(
            InteractAction,
            ETriggerEvent::Started,
            this,
            &AExpHorrorCharacter::DoInteract);
    }
}

void AExpHorrorCharacter::MoveInput(
    const FInputActionValue& Value)
{
    if (IsGameplayInputBlocked() || bIsHiding)
    {
        return;
    }

    const FVector2D Axis = Value.Get<FVector2D>();
    DoMove(Axis.X, Axis.Y);
}

void AExpHorrorCharacter::LookInput(
    const FInputActionValue& Value)
{
    if (IsGameplayInputBlocked())
    {
        return;
    }

    const FVector2D Axis = Value.Get<FVector2D>();
    DoAim(Axis.X, Axis.Y);
}

void AExpHorrorCharacter::DoAim(float Yaw, float Pitch)
{
    if (IsGameplayInputBlocked() || !GetController())
    {
        return;
    }

    if (APlayerController* PC =
        Cast<APlayerController>(GetController()))
    {
        if (PC->IsLookInputIgnored())
        {
            return;
        }
    }

    if (!bIsHiding)
    {
        AddControllerYawInput(Yaw);
        AddControllerPitchInput(Pitch);
        return;
    }

    const FRotator Current =
        GetController()->GetControlRotation();

    const float RelativeYaw = FMath::Clamp(
        FMath::FindDeltaAngleDegrees(
            HidingFacingYaw,
            Current.Yaw + Yaw),
        -HidingYawLimit,
        HidingYawLimit);

    const float NewPitch = FMath::Clamp(
        FRotator::NormalizeAxis(Current.Pitch) - Pitch,
        -HidingPitchLimit,
        HidingPitchLimit);

    GetController()->SetControlRotation(
        FRotator(
            NewPitch,
            HidingFacingYaw + RelativeYaw,
            0.0f));
}

void AExpHorrorCharacter::DoMove(
    float Right,
    float Forward)
{
    if (IsGameplayInputBlocked()
        || bIsHiding
        || !GetController())
    {
        return;
    }

    const FRotator YawRotation(
        0.0f,
        GetController()->GetControlRotation().Yaw,
        0.0f);

    const FVector ForwardDirection =
        FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

    const FVector RightDirection =
        FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

    AddMovementInput(ForwardDirection, Forward);
    AddMovementInput(RightDirection, Right);
}

void AExpHorrorCharacter::DoJumpStart()
{
    if (IsGameplayInputBlocked() || bIsHiding)
    {
        return;
    }

    Jump();
}

void AExpHorrorCharacter::DoJumpEnd()
{
    StopJumping();
}

// CROUCH

void AExpHorrorCharacter::ToggleCrouch()
{
    if (IsGameplayInputBlocked() || bIsHiding)
    {
        return;
    }

    if (IsCrouched())
    {
        UnCrouch();
    }
    else
    {
        Crouch();
    }
}

void AExpHorrorCharacter::StartCrouching()
{
    if (IsGameplayInputBlocked() || bIsHiding || IsCrouched())
    {
        return;
    }

    Crouch();
}

void AExpHorrorCharacter::StopCrouching()
{
    if (IsCrouched())
    {
        UnCrouch();
    }
}

void AExpHorrorCharacter::DoInteract()
{
    if (IsGameplayInputBlocked())
    {
        return;
    }

    if (bIsHiding)
    {
        LeaveHiding(false);
        return;
    }

    if (HorrorInteractionComponent)
    {
        HorrorInteractionComponent->TryInteract();
    }
}

bool AExpHorrorCharacter::CanBeCapturedNow() const
{
    return !IsGameplayInputBlocked() && !bIsHiding;
}

bool AExpHorrorCharacter::TryBeginCapture(AActor* Captor)
{
    UDreadboundCaptureCoordinator* Director = GetCaptureDirector();
    return CanBeCapturedNow() && IsValid(Director)
        && Director->TryStartCapture(Captor, EDreadboundCaptureKind::Dungeon);
}

void AExpHorrorCharacter::NotifyCaptureStarted()
{
    bIsCaptured = true;
    // Release the hiding spot without teleporting or changing the current
    // view before the director switches to the capture camera.
    if (IsValid(CurrentHidingSpot))
    {
        CurrentHidingSpot->ClearOccupant(this);
    }
    CurrentHidingSpot = nullptr;
    bIsHiding = false;
    Tags.Remove(TEXT("Hiding"));
    StopJumping();
    StopFootstepAudio();
    FootstepTimer = 0.0f;
    SetMobileControlsActive(false);
}

bool AExpHorrorCharacter::TryEnterHiding(
    AHorrorHidingSpot* Spot)
{
    if (IsGameplayInputBlocked()
        || bIsHiding
        || !IsValid(Spot))
    {
        return false;
    }

    UWorld* World = GetWorld();

    UCharacterMovementComponent* Movement =
        GetCharacterMovement();

    UCapsuleComponent* Capsule =
        GetCapsuleComponent();

    if (!World
        || !Movement
        || !Capsule
        || !FirstPersonCameraComponent)
    {
        return false;
    }

    if (World->GetTimeSeconds() < HidingAllowedAfter
        || !Spot->IsAvailable()
        || !Movement->IsMovingOnGround())
    {
        return false;
    }

    const float DistanceSquared = FVector::DistSquared(
        GetActorLocation(),
        Spot->GetEntranceLocation());

    if (DistanceSquared >
        FMath::Square(MaxHidingEnterDistance))
    {
        return false;
    }

    AHorrorMonster* WitnessingMonster = nullptr;

    for (TActorIterator<AHorrorMonster> It(World); It; ++It)
    {
        AHorrorMonster* Monster = *It;

        if (IsValid(Monster)
            && Monster->CanObservePlayer(this))
        {
            WitnessingMonster = Monster;
            break;
        }
    }

    SavedEntryLocation = GetActorLocation();

    const FRotator EntryRotation =
        GetActorRotation();

    SavedCapsuleCollision =
        Capsule->GetCollisionEnabled();

    bSavedMovementTickEnabled =
        Movement->IsComponentTickEnabled();

    SavedCameraParent =
        FirstPersonCameraComponent->GetAttachParent();

    SavedCameraSocket =
        FirstPersonCameraComponent->GetAttachSocketName();

    SavedCameraRelativeTransform =
        FirstPersonCameraComponent->GetRelativeTransform();

    bCameraSaved = true;

    const FVector HideLocation =
        Spot->GetHideLocation();

    const FRotator HideRotation(
        0.0f,
        Spot->GetActorRotation().Yaw,
        0.0f);

    StopJumping();
    StopFootstepAudio();
    FootstepTimer = 0.0f;

    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    Movement->SetComponentTickEnabled(false);

    Capsule->SetCollisionEnabled(
        ECollisionEnabled::NoCollision);

    if (!TeleportTo(
        HideLocation,
        HideRotation,
        false,
        true))
    {
        Capsule->SetCollisionEnabled(
            SavedCapsuleCollision);

        Movement->StopMovementImmediately();
        Movement->SetMovementMode(MOVE_Walking);

        Movement->SetComponentTickEnabled(
            bSavedMovementTickEnabled);

        bCameraSaved = false;
        SavedCameraParent.Reset();

        return false;
    }

    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    Movement->SetComponentTickEnabled(false);

    const bool bAttached =
        FirstPersonCameraComponent->AttachToComponent(
            Capsule,
            FAttachmentTransformRules::SnapToTargetNotIncludingScale);

    if (!bAttached)
    {
        TeleportTo(
            SavedEntryLocation,
            EntryRotation,
            false,
            true);

        RestoreNormalCamera();

        Capsule->SetCollisionEnabled(
            SavedCapsuleCollision);

        Movement->StopMovementImmediately();
        Movement->SetMovementMode(MOVE_Walking);

        Movement->SetComponentTickEnabled(
            bSavedMovementTickEnabled);

        return false;
    }

    FirstPersonCameraComponent->SetRelativeLocation(
        FVector::ZeroVector);

    FirstPersonCameraComponent->SetRelativeRotation(
        FRotator::ZeroRotator);

    bIsHiding = true;
    CurrentHidingSpot = Spot;
    HidingFacingYaw = HideRotation.Yaw;

    Spot->SetOccupant(this);

    if (AController* PC = GetController())
    {
        PC->SetControlRotation(HideRotation);
    }

    if (IsValid(WitnessingMonster))
    {
        WitnessingMonster->WitnessHidingEntry(
            Spot,
            SavedEntryLocation);
    }

    return true;
}

bool AExpHorrorCharacter::CanStandAt(
    const FVector& Location) const
{
    UWorld* World = GetWorld();

    const UCapsuleComponent* Capsule =
        GetCapsuleComponent();

    if (!World || !Capsule)
    {
        return false;
    }

    const FCollisionShape Shape =
        FCollisionShape::MakeCapsule(
            Capsule->GetScaledCapsuleRadius(),
            Capsule->GetScaledCapsuleHalfHeight());

    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);

    const FCollisionResponseParams Responses(
        Capsule->GetCollisionResponseToChannels());

    return !World->OverlapBlockingTestByChannel(
        Location,
        FQuat::Identity,
        Capsule->GetCollisionObjectType(),
        Shape,
        Params,
        Responses);
}

bool AExpHorrorCharacter::FindSafeExitLocation(
    AHorrorHidingSpot* Spot,
    FVector& OutLocation) const
{
    if (!IsValid(Spot))
    {
        return false;
    }

    const FVector PrimaryExit =
        Spot->GetExitLocation(false);

    if (CanStandAt(PrimaryExit))
    {
        OutLocation = PrimaryExit;
        return true;
    }

    const FVector AlternateExit =
        Spot->GetExitLocation(true);

    if (CanStandAt(AlternateExit))
    {
        OutLocation = AlternateExit;
        return true;
    }

    return false;
}

void AExpHorrorCharacter::RestoreNormalCamera()
{
    if (!bCameraSaved || !FirstPersonCameraComponent)
    {
        return;
    }

    USceneComponent* Parent =
        SavedCameraParent.Get();

    FName Socket = SavedCameraSocket;

    if (!Parent)
    {
        Parent = FirstPersonMesh;
        Socket = TEXT("head");
    }

    if (Parent)
    {
        FirstPersonCameraComponent->AttachToComponent(
            Parent,
            FAttachmentTransformRules::KeepRelativeTransform,
            Socket);

        FirstPersonCameraComponent->SetRelativeTransform(
            SavedCameraRelativeTransform);
    }

    bCameraSaved = false;
    SavedCameraParent.Reset();
}

void AExpHorrorCharacter::LeaveHiding(bool bDiscovered)
{
    if (!bIsHiding || bIsCaptured)
    {
        return;
    }

    AHorrorHidingSpot* Spot =
        CurrentHidingSpot.Get();

    if (bDiscovered)
    {
        bIsHiding = false;

        if (TryBeginCapture(FindFatherMonster()))
        {
            if (IsValid(Spot))
            {
                Spot->ClearOccupant(this);
            }

            CurrentHidingSpot = nullptr;
        }
        else
        {
            bIsHiding = true;
        }

        return;
    }

    FVector ExitLocation;

    if (IsValid(Spot))
    {
        if (!FindSafeExitLocation(Spot, ExitLocation))
        {
            UE_LOG(
                LogTemp,
                Warning,
                TEXT("HIDING: Both exit points are blocked."));

            return;
        }
    }
    else
    {
        if (!CanStandAt(SavedEntryLocation))
        {
            return;
        }

        ExitLocation = SavedEntryLocation;
    }

    const float ExitYaw = GetController()
        ? GetController()->GetControlRotation().Yaw
        : GetActorRotation().Yaw;

    const FRotator ExitRotation(
        0.0f,
        ExitYaw,
        0.0f);

    if (!TeleportTo(
        ExitLocation,
        ExitRotation,
        false,
        true))
    {
        if (UCharacterMovementComponent* Movement =
            GetCharacterMovement())
        {
            Movement->StopMovementImmediately();
            Movement->DisableMovement();
            Movement->SetComponentTickEnabled(false);
        }

        return;
    }

    RestoreNormalCamera();

    if (IsValid(Spot))
    {
        Spot->ClearOccupant(this);
    }

    CurrentHidingSpot = nullptr;
    bIsHiding = false;

    StopFootstepAudio();
    FootstepTimer = 0.0f;

    if (GetWorld())
    {
        HidingAllowedAfter =
            GetWorld()->GetTimeSeconds()
            + FMath::Max(RehideCooldown, 0.0f);
    }

    GetCapsuleComponent()->SetCollisionEnabled(
        SavedCapsuleCollision);

    if (!IsGameplayInputBlocked())
    {
        if (UCharacterMovementComponent* Movement =
            GetCharacterMovement())
        {
            Movement->StopMovementImmediately();
            Movement->SetMovementMode(MOVE_Walking);

            Movement->SetComponentTickEnabled(
                bSavedMovementTickEnabled);
        }
    }
}

AActor* AExpHorrorCharacter::FindFatherMonster() const
{
    UWorld* World = GetWorld();

    if (!World)
    {
        return nullptr;
    }

    AHorrorMonster* ClosestMonster = nullptr;

    float ClosestDistanceSquared =
        TNumericLimits<float>::Max();

    for (TActorIterator<AHorrorMonster> It(World); It; ++It)
    {
        AHorrorMonster* Monster = *It;

        if (!IsValid(Monster))
        {
            continue;
        }

        const float DistanceSquared = FVector::DistSquared(
            GetActorLocation(),
            Monster->GetActorLocation());

        if (DistanceSquared < ClosestDistanceSquared)
        {
            ClosestDistanceSquared = DistanceSquared;
            ClosestMonster = Monster;
        }
    }

    return ClosestMonster;
}