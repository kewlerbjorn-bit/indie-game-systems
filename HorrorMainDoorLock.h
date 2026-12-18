
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HorrorInteractable.h"
#include "HorrorMainDoorLock.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class USoundBase;
class AHorrorMainExitDoor;
class AHorrorPickupItem;

UCLASS(Blueprintable)
class EXPHORROR_API AHorrorMainDoorLock
    : public AActor,
    public IHorrorInteractable
{
    GENERATED_BODY()

public:
    AHorrorMainDoorLock();

    virtual void Tick(float DeltaTime) override;

    virtual void Interact_Implementation(
        AActor* Interactor) override;

    virtual FText GetInteractionText_Implementation(
        AActor* Interactor) override;

    UFUNCTION(BlueprintPure, Category = "DREADBOUND|Lock")
    bool IsUnlocked() const
    {
        return bUnlocked;
    }

    // Used by Continue to restore the lock without consuming a key.
    UFUNCTION(BlueprintCallable, Category = "DREADBOUND|Lock")
    void RestoreUnlockedState(bool bNewUnlockedState);

protected:
    virtual void BeginPlay() override;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Lock")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Lock")
    TObjectPtr<UStaticMeshComponent> LockMesh;

    UPROPERTY(
        EditInstanceOnly,
        BlueprintReadOnly,
        Category = "Lock|Setup")
    TObjectPtr<AHorrorMainExitDoor> DoorOwner;

    UPROPERTY(
        EditInstanceOnly,
        BlueprintReadOnly,
        Category = "Lock|Setup",
        meta = (ClampMin = "1", ClampMax = "3"))
    int32 LockNumber = 1;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Lock|Setup")
    FName RequiredKeyID = TEXT("MainKey01");

    // Sound played when the lock successfully unlocks.
    UPROPERTY(
        EditAnywhere,
        BlueprintReadWrite,
        Category = "Lock|Sound")
    TObjectPtr<USoundBase> UnlockSound;

    // Text displayed when the required key is missing.
    UPROPERTY(
        EditAnywhere,
        BlueprintReadWrite,
        Category = "Lock|Interaction Text")
    FText LockedText =
        FText::FromString(TEXT("Need Key to Unlock"));

    // Text displayed when the player has the required key.
    UPROPERTY(
        EditAnywhere,
        BlueprintReadWrite,
        Category = "Lock|Interaction Text")
    FText UnlockAvailableText =
        FText::FromString(TEXT("Unlock"));

    // Text displayed after this lock has been unlocked.
    UPROPERTY(
        EditAnywhere,
        BlueprintReadWrite,
        Category = "Lock|Interaction Text")
    FText UnlockedText =
        FText::FromString(TEXT("UNLOCKED"));

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Lock|Key Drop",
        meta = (ClampMin = "10.0"))
    float KeyDropDistance = 70.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Lock|Key Drop",
        meta = (ClampMin = "10.0"))
    float KeyDropSpeed = 180.0f;

private:
    void StartKeyDrop(AHorrorPickupItem* Key);

    bool bUnlocked = false;
    bool bKeyDropping = false;

    UPROPERTY(Transient)
    TObjectPtr<AHorrorPickupItem> DroppingKey;

    FVector KeyDropStartLocation = FVector::ZeroVector;
    float KeyDropElapsed = 0.0f;
};
