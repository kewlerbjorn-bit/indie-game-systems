#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HorrorInteractable.h"
#include "HorrorLockedDoor.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class USoundBase;
class USoundAttenuation;
class UHorrorInteractionComponent;

UCLASS(Blueprintable)
class EXPHORROR_API AHorrorLockedDoor
	: public AActor,
	public IHorrorInteractable
{
	GENERATED_BODY()

	friend class UHorrorSaveSubsystem;

public:
	AHorrorLockedDoor();

	virtual void Tick(float DeltaTime) override;

	virtual void Interact_Implementation(
		AActor* Interactor
	) override;

	virtual FText GetInteractionText_Implementation(
		AActor* Interactor
	) override;

	bool IsLocked() const;
	bool IsFullyOpen() const;

	bool RequestOpenForAI();
	bool RequestCloseForAI();

	void CloseForNewDay();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(
		VisibleAnywhere,
		BlueprintReadOnly,
		Category = "Door"
	)
	TObjectPtr<USceneComponent> DoorRoot;

	UPROPERTY(
		VisibleAnywhere,
		BlueprintReadOnly,
		Category = "Door"
	)
	TObjectPtr<USceneComponent> DoorHinge;

	UPROPERTY(
		VisibleAnywhere,
		BlueprintReadOnly,
		Category = "Door"
	)
	TObjectPtr<UStaticMeshComponent> DoorMesh;

	UPROPERTY(
		EditAnywhere,
		BlueprintReadWrite,
		Category = "Door|Display"
	)
	FText DoorName = NSLOCTEXT(
		"HorrorDoors",
		"DefaultDoorName",
		"Door"
	);

	UPROPERTY(
		EditAnywhere,
		BlueprintReadOnly,
		Category = "Door|Lock"
	)
	FName RequiredKeyID = TEXT("StorageKey");

	UPROPERTY(
		EditAnywhere,
		BlueprintReadOnly,
		Category = "Door|Lock"
	)
	bool bStartsLocked = true;

	UPROPERTY(
		EditAnywhere,
		BlueprintReadOnly,
		Category = "Door|Movement"
	)
	float OpenAngle = 90.0f;

	UPROPERTY(
		EditAnywhere,
		BlueprintReadOnly,
		Category = "Door|Movement"
	)
	float OpenSpeed = 90.0f;

	UPROPERTY(
		EditAnywhere,
		BlueprintReadWrite,
		Category = "Door|Sound"
	)
	TObjectPtr<USoundBase> OpenSound;

	UPROPERTY(
		EditAnywhere,
		BlueprintReadWrite,
		Category = "Door|Sound"
	)
	TObjectPtr<USoundBase> CloseSound;

	// Assign a Sound Attenuation asset here so door sounds fade with distance.
	// If left unset, the sound asset's own attenuation settings may be used.
	UPROPERTY(
		EditAnywhere,
		BlueprintReadWrite,
		Category = "Door|Sound",
		meta = (DisplayName = "Door Sound Attenuation")
	)
	TObjectPtr<USoundAttenuation> DoorSoundAttenuation;

	UPROPERTY(
		EditAnywhere,
		BlueprintReadWrite,
		Category = "Door|Sound",
		meta = (ClampMin = "0.0", UIMin = "0.0")
	)
	float OpenSoundVolume = 1.0f;

	UPROPERTY(
		EditAnywhere,
		BlueprintReadWrite,
		Category = "Door|Sound",
		meta = (ClampMin = "0.0", UIMin = "0.0")
	)
	float CloseSoundVolume = 1.0f;

	UPROPERTY(
		EditAnywhere,
		BlueprintReadOnly,
		Category = "Door|Safety"
	)
	float ClosingSafetyMargin = 20.0f;

private:
	void SetOpenTarget(bool bOpen);
	void UpdateNavigation();
	bool IsSwingOccupied() const;

	bool bLocked = true;
	bool bTargetOpen = false;
	bool bClosePending = false;

	float CurrentAngle = 0.0f;
	float TargetAngle = 0.0f;

	FRotator ClosedRotation = FRotator::ZeroRotator;

	float SwingRadius = 120.0f;
	float SwingHalfHeight = 100.0f;
	float SwingCenterZ = 100.0f;
};
