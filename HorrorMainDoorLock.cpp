
#include "HorrorMainDoorLock.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "HorrorInteractionComponent.h"
#include "HorrorMainExitDoor.h"
#include "HorrorPickupItem.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

AHorrorMainDoorLock::AHorrorMainDoorLock()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(
        TEXT("SceneRoot"));

    SetRootComponent(SceneRoot);

    LockMesh = CreateDefaultSubobject<UStaticMeshComponent>(
        TEXT("LockMesh"));

    LockMesh->SetupAttachment(SceneRoot);

    LockMesh->SetCollisionProfileName(
        TEXT("BlockAll"));

    LockMesh->SetCollisionResponseToChannel(
        ECC_Visibility,
        ECR_Block);

    UnlockSound = nullptr;
}

void AHorrorMainDoorLock::BeginPlay()
{
    Super::BeginPlay();

    if (IsValid(DoorOwner) &&
        IsValid(DoorOwner->GetLockAttachmentComponent()))
    {
        AttachToComponent(
            DoorOwner->GetLockAttachmentComponent(),
            FAttachmentTransformRules::KeepWorldTransform);
    }
    else
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT(
                "DREADBOUND: Exit lock %s has no valid DoorOwner "
                "or door attachment. Check the placed actor's settings."
            ),
            *GetName()
        );
    }
}

void AHorrorMainDoorLock::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!bKeyDropping)
    {
        SetActorTickEnabled(false);
        return;
    }

    if (!IsValid(DroppingKey))
    {
        DroppingKey = nullptr;
        bKeyDropping = false;
        SetActorTickEnabled(false);
        return;
    }

    KeyDropElapsed += DeltaTime;

    const float Distance = FMath::Min(
        KeyDropElapsed * FMath::Max(KeyDropSpeed, 10.0f),
        FMath::Max(KeyDropDistance, 10.0f));

    DroppingKey->SetActorLocation(
        KeyDropStartLocation - FVector(0.0f, 0.0f, Distance),
        false,
        nullptr,
        ETeleportType::TeleportPhysics);

    if (Distance >= FMath::Max(KeyDropDistance, 10.0f))
    {
        DroppingKey->Destroy();
        DroppingKey = nullptr;
        bKeyDropping = false;
        SetActorTickEnabled(false);
    }
}

FText AHorrorMainDoorLock::GetInteractionText_Implementation(
    AActor* Interactor)
{
    // Display the custom unlocked text.
    if (bUnlocked)
    {
        return UnlockedText;
    }

    if (!IsValid(DoorOwner) ||
        DoorOwner->IsDoorOpen() ||
        LockNumber < 1 ||
        LockNumber > 3)
    {
        return FText::GetEmpty();
    }

    const UHorrorInteractionComponent* Inventory =
        IsValid(Interactor)
        ? Interactor->FindComponentByClass<
        UHorrorInteractionComponent>()
        : nullptr;

    // Display the custom text when the player has the correct key.
    if (IsValid(Inventory) &&
        Inventory->HasKey(RequiredKeyID))
    {
        return UnlockAvailableText;
    }

    // Display the custom text when the player lacks the key.
    return LockedText;
}

void AHorrorMainDoorLock::Interact_Implementation(
    AActor* Interactor)
{
    if (bUnlocked ||
        !IsValid(Interactor) ||
        !IsValid(DoorOwner) ||
        DoorOwner->IsDoorOpen() ||
        LockNumber < 1 ||
        LockNumber > 3 ||
        RequiredKeyID.IsNone())
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT(
                "DREADBOUND: Exit lock interaction rejected. "
                "Lock=%s Number=%d DoorOwner=%s Unlocked=%d"
            ),
            *GetName(),
            LockNumber,
            *GetNameSafe(DoorOwner),
            bUnlocked
        );

        return;
    }

    UHorrorInteractionComponent* Inventory =
        Interactor->FindComponentByClass<
        UHorrorInteractionComponent>();

    if (!IsValid(Inventory) ||
        !Inventory->HasKey(RequiredKeyID))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT(
                "DREADBOUND: Exit lock %d cannot unlock: "
                "required key is missing."
            ),
            LockNumber
        );

        return;
    }

    AHorrorPickupItem* Key =
        Inventory->ConsumeHeldKey(RequiredKeyID);

    if (!IsValid(Key))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT(
                "DREADBOUND: Exit lock %d could not consume "
                "the required held key."
            ),
            LockNumber
        );

        return;
    }

    bUnlocked = true;

    // Play the existing unlock sound after successful key consumption.
    if (IsValid(UnlockSound))
    {
        UGameplayStatics::PlaySoundAtLocation(
            this,
            UnlockSound,
            GetActorLocation());
    }

    UE_LOG(
        LogTemp,
        Warning,
        TEXT(
            "DREADBOUND: Registering unlocked exit lock %d "
            "with door %s."
        ),
        LockNumber,
        *GetNameSafe(DoorOwner)
    );

    DoorOwner->RegisterLockUnlocked(LockNumber);

    StartKeyDrop(Key);
}

void AHorrorMainDoorLock::RestoreUnlockedState(
    bool bNewUnlockedState)
{
    bUnlocked = bNewUnlockedState;

    if (bKeyDropping)
    {
        bKeyDropping = false;
        SetActorTickEnabled(false);
    }

    DroppingKey = nullptr;

    UE_LOG(
        LogTemp,
        Log,
        TEXT(
            "DREADBOUND: Restored exit lock %d. Unlocked=%d"
        ),
        LockNumber,
        bUnlocked
    );
}

void AHorrorMainDoorLock::StartKeyDrop(
    AHorrorPickupItem* Key)
{
    if (!IsValid(Key))
    {
        return;
    }

    Key->DetachFromActor(
        FDetachmentTransformRules::KeepWorldTransform);

    Key->SetActorEnableCollision(false);
    Key->SetActorHiddenInGame(false);

    Key->SetActorLocation(
        GetActorLocation(),
        false,
        nullptr,
        ETeleportType::TeleportPhysics);

    DroppingKey = Key;
    KeyDropStartLocation = Key->GetActorLocation();
    KeyDropElapsed = 0.0f;
    bKeyDropping = true;

    SetActorTickEnabled(true);
}
