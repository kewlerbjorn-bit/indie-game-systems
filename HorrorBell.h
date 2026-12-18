
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HorrorInteractable.h"
#include "HorrorBell.generated.h"

class UStaticMeshComponent;
class USoundBase;
class AHorrorBellPuzzle;

UCLASS()
class EXPHORROR_API AHorrorBell : public AActor, public IHorrorInteractable
{
    GENERATED_BODY()

public:
    AHorrorBell();

    virtual FText GetInteractionText_Implementation(
        AActor* Interactor) override;

    virtual void Interact_Implementation(
        AActor* Interactor) override;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> BellMesh;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Bell")
    TObjectPtr<AHorrorBellPuzzle> PuzzleOwner = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bell",
        meta = (ClampMin = "1", ClampMax = "4"))
    int32 BellNumber = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bell|Audio")
    TObjectPtr<USoundBase> BellSound = nullptr;

public:
    UFUNCTION(BlueprintPure, Category = "Bell")
    int32 GetBellNumber() const { return BellNumber; }
};
