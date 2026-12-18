#include "HorrorMainExitDoor.h"
#include "DreadboundTravel.h"
#include "HorrorFigureCollectible.h"
#include "Engine/Engine.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

AHorrorMainExitDoor::AHorrorMainExitDoor()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;

    DoorRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DoorRoot"));
    SetRootComponent(DoorRoot);
    DoorRoot->SetMobility(EComponentMobility::Movable);

    DoorHinge = CreateDefaultSubobject<USceneComponent>(TEXT("DoorHinge"));
    DoorHinge->SetupAttachment(DoorRoot);
    DoorHinge->SetMobility(EComponentMobility::Movable);

    DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
    DoorMesh->SetupAttachment(DoorHinge);
    DoorMesh->SetMobility(EComponentMobility::Movable);

    // Preserve the existing door mesh offsets.
    DoorMesh->SetRelativeLocation(FVector(0.0f, 50.0f, 100.0f));
    DoorMesh->SetRelativeScale3D(FVector(0.15f, 1.0f, 2.0f));

    DoorMesh->SetCollisionProfileName(TEXT("BlockAll"));
    DoorMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    DoorMesh->SetGenerateOverlapEvents(false);
}

FText AHorrorMainExitDoor::GetInteractionText_Implementation(AActor* Interactor)
{
    if (bDoorOpen || bOpening)
    {
        return bDoorOpen && bEscapeTravelFailed && !bUseFiguresInsteadOfLocks
            ? NSLOCTEXT("DreadboundExit", "RetryEscape", "Try leaving again")
            : FText::GetEmpty();
    }

    if (bUseFiguresInsteadOfLocks || bRequireFigures)
    {
        return FText::FromString(FString::Printf(
            TEXT("I need to free %d souls to open the door"),
            FMath::Max(RequiredFigureCount, 1)));
    }

    return AreAllLocksUnlocked()
        ? FText::FromString(TEXT("Open door"))
        : FText::FromString(TEXT("Unlock all locks"));
}

void AHorrorMainExitDoor::Interact_Implementation(AActor* Interactor)
{
    if (bDoorOpen && bEscapeTravelFailed && !bUseFiguresInsteadOfLocks)
    {
        BeginEscapeSequence();
    }
    else if (AreOpeningRequirementsMet())
    {
        StartOpening();
    }
}

void AHorrorMainExitDoor::BeginPlay()
{
    Super::BeginPlay();

    if (IsValid(DoorHinge))
    {
        ClosedRotation = DoorHinge->GetRelativeRotation();
    }

    SetActorTickEnabled(true);

    UE_LOG(LogTemp, Log,
        TEXT("DREADBOUND: Main exit door BeginPlay: %s"), *GetName());
}

void AHorrorMainExitDoor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    ReleaseEscapeInput();
    Super::EndPlay(EndPlayReason);
}

void AHorrorMainExitDoor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (bDoorOpen || !IsValid(DoorHinge))
    {
        SetActorTickEnabled(false);
        return;
    }

    if (!bOpening)
    {
        if (AreOpeningRequirementsMet())
        {
            StartOpening();
        }
        return;
    }

    CurrentAngle = FMath::FInterpConstantTo(
        CurrentAngle,
        TargetAngle,
        DeltaTime,
        FMath::Max(OpenSpeed, 1.0f));

    if (FMath::IsNearlyEqual(CurrentAngle, TargetAngle, 0.01f))
    {
        CurrentAngle = TargetAngle;
        bDoorOpen = true;
        bOpening = false;
    }

    FRotator NewRotation = ClosedRotation;
    NewRotation.Yaw += CurrentAngle;
    DoorHinge->SetRelativeRotation(NewRotation);

    if (bDoorOpen)
    {
        SetActorTickEnabled(false);
        // Figure-gated doors are ordinary doors: opening them must not
        // trigger the ending-level travel used by the original key-lock exit.
        if (!bUseFiguresInsteadOfLocks)
        {
            BeginEscapeSequence();
        }
    }
}

void AHorrorMainExitDoor::RegisterLockUnlocked(int32 LockNumber)
{
    switch (LockNumber)
    {
    case 1:
        bLockOneUnlocked = true;
        break;

    case 2:
        bLockTwoUnlocked = true;
        break;

    case 3:
        bLockThreeUnlocked = true;
        break;

    default:
        UE_LOG(LogTemp, Warning,
            TEXT("DREADBOUND: Invalid exit lock number %d"), LockNumber);
        return;
    }

    UE_LOG(LogTemp, Warning,
        TEXT("DREADBOUND: Exit lock %d registered. States: %d, %d, %d. All unlocked: %d"),
        LockNumber,
        bLockOneUnlocked,
        bLockTwoUnlocked,
        bLockThreeUnlocked,
        AreAllLocksUnlocked());

    if (AreAllLocksUnlocked())
    {
        SetActorTickEnabled(true);
    }
}

bool AHorrorMainExitDoor::AreAllLocksUnlocked() const
{
    return bLockOneUnlocked && bLockTwoUnlocked && bLockThreeUnlocked;
}

int32 AHorrorMainExitDoor::GetCollectedFigureCount() const
{
    int32 Count = 0;
    TSet<FName> CollectedIDs;
    if (!GetWorld())
    {
        return Count;
    }

    for (TActorIterator<AHorrorFigureCollectible> It(GetWorld()); It; ++It)
    {
        if (It->IsCollected() && !It->GetFigureID().IsNone() &&
            !CollectedIDs.Contains(It->GetFigureID()))
        {
            CollectedIDs.Add(It->GetFigureID());
            ++Count;
        }
    }
    return Count;
}

bool AHorrorMainExitDoor::AreAllFiguresCollected() const
{
    return !bRequireFigures ||
        GetCollectedFigureCount() >= FMath::Max(RequiredFigureCount, 1);
}

bool AHorrorMainExitDoor::AreOpeningRequirementsMet() const
{
    if (bUseFiguresInsteadOfLocks)
    {
        return GetCollectedFigureCount() >= FMath::Max(RequiredFigureCount, 1);
    }

    return AreAllLocksUnlocked() &&
        (!bRequireFigures || AreAllFiguresCollected());
}

bool AHorrorMainExitDoor::IsDoorOpen() const
{
    return bDoorOpen;
}

bool AHorrorMainExitDoor::IsLockNumberUnlocked(int32 LockNumber) const
{
    switch (LockNumber)
    {
    case 1:
        return bLockOneUnlocked;

    case 2:
        return bLockTwoUnlocked;

    case 3:
        return bLockThreeUnlocked;

    default:
        return false;
    }
}

USceneComponent* AHorrorMainExitDoor::GetLockAttachmentComponent() const
{
    return DoorMesh;
}

void AHorrorMainExitDoor::RestoreExitState(
    bool bLockOne,
    bool bLockTwo,
    bool bLockThree,
    float SavedAngle,
    bool bWasDoorOpen,
    bool bWasOpening)
{
    bLockOneUnlocked = bLockOne;
    bLockTwoUnlocked = bLockTwo;
    bLockThreeUnlocked = bLockThree;

    CurrentAngle = FMath::Clamp(SavedAngle, 0.0f, FMath::Abs(OpenAngle));

    TargetAngle = OpenAngle;
    bDoorOpen = bWasDoorOpen;
    bOpening = bWasOpening && !bDoorOpen;
    bEscapeSequenceStarted = false;
    bEscapeTravelFailed = bDoorOpen && !bUseFiguresInsteadOfLocks;

    if (IsValid(DoorHinge))
    {
        FRotator RestoredRotation = ClosedRotation;
        RestoredRotation.Yaw += CurrentAngle;
        DoorHinge->SetRelativeRotation(RestoredRotation);
    }

    SetActorTickEnabled(bOpening);

    UE_LOG(LogTemp, Warning,
        TEXT("DREADBOUND: Exit restored. Locks=%d,%d,%d Angle=%.2f Open=%d Opening=%d"),
        bLockOneUnlocked,
        bLockTwoUnlocked,
        bLockThreeUnlocked,
        CurrentAngle,
        bDoorOpen,
        bOpening);

    if (AreOpeningRequirementsMet() && !bDoorOpen && !bOpening)
    {
        StartOpening();
    }
}

void AHorrorMainExitDoor::StartOpening()
{
    if (bOpening || bDoorOpen || bEscapeSequenceStarted ||
        !IsValid(DoorHinge) || !AreOpeningRequirementsMet())
    {
        return;
    }

    bOpening = true;
    CurrentAngle = FMath::Clamp(CurrentAngle, 0.0f, FMath::Abs(OpenAngle));
    TargetAngle = OpenAngle;

    if (IsValid(OpenSound))
    {
        UGameplayStatics::PlaySoundAtLocation(
            this,
            OpenSound,
            DoorHinge->GetComponentLocation(),
            FRotator::ZeroRotator,
            OpenSoundVolume,
            1.0f,
            0.0f,
            DoorSoundAttenuation.Get(),
            nullptr,
            this);
    }

    UE_LOG(LogTemp, Warning,
        TEXT("DREADBOUND: Door opening started. Angle=%.2f Target=%.2f"),
        CurrentAngle,
        TargetAngle);

    SetActorTickEnabled(true);
}

void AHorrorMainExitDoor::BeginEscapeSequence()
{
    if (bEscapeSequenceStarted || !bDoorOpen)
    {
        return;
    }

    const FName Destination = DreadboundTravel::ResolveMap(EndingLevel);
    if (Destination.IsNone() || !GEngine || !GetWorld())
    {
        bEscapeTravelFailed = true;
        UE_LOG(LogTemp, Error, TEXT("DREADBOUND: Ending map '%s' is unavailable. Player input was not locked."), *EndingLevel.ToString());
        return;
    }

    bEscapeSequenceStarted = true;
    bEscapeTravelFailed = false;
    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        EscapePlayerController = PC;
        PC->SetIgnoreMoveInput(true);
        PC->SetIgnoreLookInput(true);
    }

    EscapeTravelFailureHandle = GEngine->OnTravelFailure().AddUObject(
        this, &AHorrorMainExitDoor::HandleEscapeTravelFailure);
    UE_LOG(LogTemp, Log, TEXT("DREADBOUND: Escape triggered, opening '%s'."), *Destination.ToString());
    UGameplayStatics::OpenLevel(this, Destination);
}

void AHorrorMainExitDoor::HandleEscapeTravelFailure(UWorld* World, ETravelFailure::Type, const FString& Error)
{
    if (!bEscapeSequenceStarted || World != GetWorld())
    {
        return;
    }

    ReleaseEscapeInput();
    bEscapeSequenceStarted = false;
    bEscapeTravelFailed = true;
    UE_LOG(LogTemp, Error, TEXT("DREADBOUND: Escape travel failed: %s"), *Error);
}

void AHorrorMainExitDoor::ReleaseEscapeInput()
{
    if (GEngine && EscapeTravelFailureHandle.IsValid())
    {
        GEngine->OnTravelFailure().Remove(EscapeTravelFailureHandle);
        EscapeTravelFailureHandle.Reset();
    }
    if (APlayerController* PC = EscapePlayerController.Get())
    {
        PC->SetIgnoreMoveInput(false);
        PC->SetIgnoreLookInput(false);
    }
    EscapePlayerController.Reset();
}
