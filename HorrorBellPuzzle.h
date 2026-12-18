
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HorrorBellPuzzle.generated.h"

class AHorrorBellGate;
class USoundBase;

UCLASS()
class EXPHORROR_API AHorrorBellPuzzle : public AActor
{
    GENERATED_BODY()

public:
    AHorrorBellPuzzle();

    UFUNCTION(BlueprintCallable, Category = "Bell Puzzle")
    void RegisterBellPressed(int32 BellNumber);

    UFUNCTION(BlueprintPure, Category = "Bell Puzzle")
    bool IsPuzzleSolved() const { return bPuzzleSolved; }

    UFUNCTION(BlueprintPure, Category = "Bell Puzzle")
    int32 GetSequenceProgress() const { return SequenceProgress; }

protected:
    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Bell Puzzle")
    TObjectPtr<AHorrorBellGate> GateToOpen = nullptr;

    // Default order: Bell 3, Bell 1, Bell 4, Bell 2.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bell Puzzle",
        meta = (ClampMin = "1", ClampMax = "4"))
    TArray<int32> CorrectSequence = { 3, 1, 4, 2 };

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bell Puzzle|Audio")
    TObjectPtr<USoundBase> WrongBellSound = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bell Puzzle|Audio")
    TObjectPtr<USoundBase> SolvedSound = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bell Puzzle|State")
    int32 SequenceProgress = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bell Puzzle|State")
    bool bPuzzleSolved = false;
};
