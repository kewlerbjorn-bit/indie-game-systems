
#include "HorrorBell.h"

#include "HorrorBellPuzzle.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

AHorrorBell::AHorrorBell()
{
    PrimaryActorTick.bCanEverTick = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    BellMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BellMesh"));
    BellMesh->SetupAttachment(SceneRoot);
    BellMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    BellMesh->SetCollisionResponseToAllChannels(ECR_Block);
}

FText AHorrorBell::GetInteractionText_Implementation(AActor* Interactor)
{
    return FText::FromString(
        FString::Printf(TEXT("Ring Bell %d"), BellNumber));
}

void AHorrorBell::Interact_Implementation(AActor* Interactor)
{
    if (BellSound)
    {
        UGameplayStatics::PlaySoundAtLocation(
            this, BellSound, GetActorLocation());
    }

    if (IsValid(PuzzleOwner))
    {
        PuzzleOwner->RegisterBellPressed(BellNumber);
    }
}
