#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/EngineBaseTypes.h"
#include "HorrorInteractable.h"
#include "HorrorMainExitDoor.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class USoundBase;
class USoundAttenuation;
class APlayerController;

UCLASS(Blueprintable)
class EXPHORROR_API AHorrorMainExitDoor : public AActor, public IHorrorInteractable
{
    GENERATED_BODY()

public:
    AHorrorMainExitDoor();

    virtual FText GetInteractionText_Implementation(AActor* Interactor) override;
    virtual void Interact_Implementation(AActor* Interactor) override;

    virtual void Tick(float DeltaTime) override;

    UFUNCTION(BlueprintCallable, Category = "DREADBOUND|Exit")
    void RegisterLockUnlocked(int32 LockNumber);

    UFUNCTION(BlueprintPure, Category = "DREADBOUND|Exit")
    bool AreAllLocksUnlocked() const;

    UFUNCTION(BlueprintPure, Category = "DREADBOUND|Exit|Figures")
    int32 GetCollectedFigureCount() const;

    UFUNCTION(BlueprintPure, Category = "DREADBOUND|Exit|Figures")
    bool AreAllFiguresCollected() const;

    UFUNCTION(BlueprintPure, Category = "DREADBOUND|Exit|Figures")
    int32 GetRequiredFigureCount() const { return FMath::Max(RequiredFigureCount, 1); }

    UFUNCTION(BlueprintPure, Category = "DREADBOUND|Exit|Figures")
    bool UsesFigureRequirement() const { return bRequireFigures || bUseFiguresInsteadOfLocks; }

    UFUNCTION(BlueprintPure, Category = "DREADBOUND|Exit")
    bool IsDoorOpen() const;

    UFUNCTION(BlueprintPure, Category = "DREADBOUND|Exit")
    USceneComponent* GetLockAttachmentComponent() const;

    UFUNCTION(BlueprintPure, Category = "DREADBOUND|Exit|Save")
    float GetCurrentDoorAngle() const
    {
        return CurrentAngle;
    }

    UFUNCTION(BlueprintPure, Category = "DREADBOUND|Exit|Save")
    bool IsDoorOpening() const
    {
        return bOpening;
    }

    UFUNCTION(BlueprintPure, Category = "DREADBOUND|Exit|Save")
    bool IsLockNumberUnlocked(int32 LockNumber) const;

    UFUNCTION(BlueprintCallable, Category = "DREADBOUND|Exit|Save")
    void RestoreExitState(
        bool bLockOne,
        bool bLockTwo,
        bool bLockThree,
        float SavedAngle,
        bool bWasDoorOpen,
        bool bWasOpening);

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
    TObjectPtr<USceneComponent> DoorRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
    TObjectPtr<USceneComponent> DoorHinge;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
    TObjectPtr<UStaticMeshComponent> DoorMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Movement")
    float OpenAngle = 90.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Movement")
    float OpenSpeed = 90.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Sound")
    TObjectPtr<USoundBase> OpenSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Sound")
    TObjectPtr<USoundAttenuation> DoorSoundAttenuation;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Sound",
        meta = (ClampMin = "0.0"))
    float OpenSoundVolume = 1.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DREADBOUND|Ending")
    FName EndingLevel = TEXT("/Game/HorrorGame/Ending_Level");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DREADBOUND|Ending|Figures")
    bool bRequireFigures = true;

    // When enabled, the three physical key locks are ignored and the door
    // opens as soon as the required unique figures have been collected.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DREADBOUND|Ending|Figures",
        meta = (DisplayName = "Use Figures Instead Of Key Locks"))
    bool bUseFiguresInsteadOfLocks = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DREADBOUND|Ending|Figures", meta = (ClampMin = "1"))
    int32 RequiredFigureCount = 10;

private:
    void StartOpening();
    void BeginEscapeSequence();
    void HandleEscapeTravelFailure(UWorld* World, ETravelFailure::Type Failure, const FString& Error);
    void ReleaseEscapeInput();

    FDelegateHandle EscapeTravelFailureHandle;
    TWeakObjectPtr<APlayerController> EscapePlayerController;
    bool bEscapeTravelFailed = false;
    bool AreOpeningRequirementsMet() const;

    bool bLockOneUnlocked = false;
    bool bLockTwoUnlocked = false;
    bool bLockThreeUnlocked = false;

    bool bOpening = false;
    bool bDoorOpen = false;
    bool bEscapeSequenceStarted = false;

    float CurrentAngle = 0.0f;
    float TargetAngle = 0.0f;

    FRotator ClosedRotation = FRotator::ZeroRotator;
};
