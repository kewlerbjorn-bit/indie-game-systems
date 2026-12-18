
#include "HorrorBellGate.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

AHorrorBellGate::AHorrorBellGate()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    GateMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GateMesh"));
    GateMesh->SetupAttachment(SceneRoot);
    GateMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    GateMesh->SetCollisionResponseToAllChannels(ECR_Block);
}

void AHorrorBellGate::BeginPlay()
{
    Super::BeginPlay();

    ClosedRelativeLocation = GateMesh->GetRelativeLocation();
    bGateOpen = false;
    bIsOpening = false;

    SetActorTickEnabled(false);
}

void AHorrorBellGate::OpenGate()
{
    if (bGateOpen || bIsOpening || !IsValid(GateMesh))
    {
        return;
    }

    bIsOpening = true;

    // Play the sound once when the gate begins opening.
    if (IsValid(GateOpeningSound))
    {
        UGameplayStatics::PlaySoundAtLocation(
            this,
            GateOpeningSound,
            GetActorLocation(),
            GateOpeningSoundVolume
        );
    }

    SetActorTickEnabled(true);
}

void AHorrorBellGate::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!bIsOpening || !IsValid(GateMesh))
    {
        SetActorTickEnabled(false);
        return;
    }

    const FVector TargetLocation =
        ClosedRelativeLocation + FVector(0.0f, 0.0f, OpenDistance);

    const FVector CurrentLocation = GateMesh->GetRelativeLocation();

    const FVector NewLocation = FMath::VInterpConstantTo(
        CurrentLocation,
        TargetLocation,
        DeltaTime,
        OpenSpeed
    );

    GateMesh->SetRelativeLocation(NewLocation);

    if (FVector::DistSquared(NewLocation, TargetLocation) <= 1.0f)
    {
        GateMesh->SetRelativeLocation(TargetLocation);

        bIsOpening = false;
        bGateOpen = true;

        SetActorTickEnabled(false);

        UE_LOG(
            LogTemp,
            Display,
            TEXT("Bell gate opened.")
        );
    }
}
