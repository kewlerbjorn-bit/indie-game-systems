#include "HorrorFigureCollectible.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

AHorrorFigureCollectible::AHorrorFigureCollectible()
{
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    FigureMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FigureMesh"));
    FigureMesh->SetupAttachment(SceneRoot);
    FigureMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    InteractionCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionCollision"));
    InteractionCollision->SetupAttachment(SceneRoot);
    InteractionCollision->SetBoxExtent(FVector(45.0f, 45.0f, 70.0f));
    InteractionCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    InteractionCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
    InteractionCollision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

void AHorrorFigureCollectible::BeginPlay()
{
    Super::BeginPlay();
    ApplyCollectedState();
}

FText AHorrorFigureCollectible::GetInteractionText_Implementation(AActor* Interactor)
{
    return bCollected ? FText::GetEmpty() : InteractionText;
}

void AHorrorFigureCollectible::Interact_Implementation(AActor* Interactor)
{
    if (!bCollected && IsValid(Interactor))
    {
        bCollected = true;
        ApplyCollectedState();
        if (CollectSound)
        {
            UGameplayStatics::PlaySoundAtLocation(this, CollectSound, GetActorLocation(),
                FRotator::ZeroRotator, CollectSoundVolume);
        }
    }
}

void AHorrorFigureCollectible::RestoreCollectedState(bool bNewCollected)
{
    bCollected = bNewCollected;
    ApplyCollectedState();
}

void AHorrorFigureCollectible::ApplyCollectedState()
{
    SetActorHiddenInGame(bCollected);
    SetActorEnableCollision(!bCollected);
    if (InteractionCollision)
    {
        InteractionCollision->SetCollisionEnabled(
            bCollected ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
    }
}
