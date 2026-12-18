
#include "HorrorBellPuzzle.h"

#include "HorrorBellGate.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

AHorrorBellPuzzle::AHorrorBellPuzzle()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AHorrorBellPuzzle::RegisterBellPressed(int32 BellNumber)
{
    if (bPuzzleSolved || CorrectSequence.Num() == 0)
    {
        return;
    }

    if (!CorrectSequence.IsValidIndex(SequenceProgress))
    {
        SequenceProgress = 0;
    }

    if (BellNumber != CorrectSequence[SequenceProgress])
    {
        SequenceProgress = 0;

        if (WrongBellSound)
        {
            UGameplayStatics::PlaySoundAtLocation(
                this, WrongBellSound, GetActorLocation());
        }

        UE_LOG(LogTemp, Display,
            TEXT("Bell puzzle: wrong bell. Sequence reset."));
        return;
    }

    ++SequenceProgress;

    UE_LOG(LogTemp, Display,
        TEXT("Bell puzzle progress: %d / %d"),
        SequenceProgress, CorrectSequence.Num());

    if (SequenceProgress >= CorrectSequence.Num())
    {
        bPuzzleSolved = true;

        if (SolvedSound)
        {
            UGameplayStatics::PlaySoundAtLocation(
                this, SolvedSound, GetActorLocation());
        }

        if (IsValid(GateToOpen))
        {
            GateToOpen->OpenGate();
        }
        else
        {
            UE_LOG(LogTemp, Warning,
                TEXT("Bell puzzle solved, but Gate To Open is not assigned."));
        }
    }
}
