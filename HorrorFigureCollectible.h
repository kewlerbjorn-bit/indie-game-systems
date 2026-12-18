#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HorrorInteractable.h"
#include "HorrorFigureCollectible.generated.h"

class UBoxComponent;
class USceneComponent;
class UStaticMeshComponent;
class USoundBase;

UCLASS(Blueprintable)
class EXPHORROR_API AHorrorFigureCollectible : public AActor, public IHorrorInteractable
{
    GENERATED_BODY()
    friend class UHorrorSaveSubsystem;

public:
    AHorrorFigureCollectible();
    virtual FText GetInteractionText_Implementation(AActor* Interactor) override;
    virtual void Interact_Implementation(AActor* Interactor) override;

    UFUNCTION(BlueprintPure, Category = "DREADBOUND|Figures")
    bool IsCollected() const { return bCollected; }

    UFUNCTION(BlueprintPure, Category = "DREADBOUND|Figures")
    FName GetFigureID() const { return FigureID.IsNone() ? GetFName() : FigureID; }

    UFUNCTION(BlueprintCallable, Category = "DREADBOUND|Figures|Save")
    void RestoreCollectedState(bool bNewCollected);

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> FigureMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UBoxComponent> InteractionCollision;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Figure")
    FName FigureID = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Figure")
    FText InteractionText = FText::FromString(TEXT("Free soul"));

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Figure|Audio")
    TObjectPtr<USoundBase> CollectSound = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Figure|Audio", meta = (ClampMin = "0.0"))
    float CollectSoundVolume = 1.0f;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, SaveGame, Category = "Figure|State")
    bool bCollected = false;

private:
    void ApplyCollectedState();
};
