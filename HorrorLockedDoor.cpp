#include "HorrorLockedDoor.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HorrorInteractionComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

AHorrorLockedDoor::AHorrorLockedDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	DoorRoot = CreateDefaultSubobject<USceneComponent>(
		TEXT("DoorRoot")
	);

	SetRootComponent(DoorRoot);
	DoorRoot->SetMobility(EComponentMobility::Movable);

	DoorHinge = CreateDefaultSubobject<USceneComponent>(
		TEXT("DoorHinge")
	);

	DoorHinge->SetupAttachment(DoorRoot);
	DoorHinge->SetMobility(EComponentMobility::Movable);

	DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(
		TEXT("DoorMesh")
	);

	DoorMesh->SetupAttachment(DoorHinge);
	DoorMesh->SetMobility(EComponentMobility::Movable);

	DoorMesh->SetRelativeLocation(
		FVector(0.0f, 50.0f, 100.0f)
	);

	DoorMesh->SetRelativeScale3D(
		FVector(0.15f, 1.0f, 2.0f)
	);

	DoorMesh->SetCollisionProfileName(TEXT("BlockAll"));

	DoorMesh->SetCollisionResponseToChannel(
		ECC_Visibility,
		ECR_Block
	);

	DoorMesh->SetGenerateOverlapEvents(false);
}

void AHorrorLockedDoor::BeginPlay()
{
	Super::BeginPlay();

	bLocked = bStartsLocked;
	ClosedRotation = DoorHinge->GetRelativeRotation();

	FVector Min;
	FVector Max;

	DoorMesh->GetLocalBounds(Min, Max);

	const FVector HingeLocation =
		DoorHinge->GetComponentLocation();

	double LowZ = HingeLocation.Z;
	double HighZ = HingeLocation.Z;

	SwingRadius = 1.0f;

	for (int32 Index = 0; Index < 8; ++Index)
	{
		const FVector Corner(
			(Index & 1) ? Max.X : Min.X,
			(Index & 2) ? Max.Y : Min.Y,
			(Index & 4) ? Max.Z : Min.Z
		);

		const FVector WorldCorner =
			DoorMesh->GetComponentTransform().TransformPosition(
				Corner
			);

		SwingRadius = FMath::Max(
			SwingRadius,
			static_cast<float>(
				FVector::Dist2D(
					WorldCorner,
					HingeLocation
				)
				)
		);

		LowZ = FMath::Min(
			LowZ,
			static_cast<double>(WorldCorner.Z)
		);

		HighZ = FMath::Max(
			HighZ,
			static_cast<double>(WorldCorner.Z)
		);
	}

	SwingCenterZ = static_cast<float>(
		(LowZ + HighZ) * 0.5 - HingeLocation.Z
		);

	SwingHalfHeight = FMath::Max(
		1.0f,
		static_cast<float>((HighZ - LowZ) * 0.5)
	);

	UpdateNavigation();
}

FText AHorrorLockedDoor::GetInteractionText_Implementation(
	AActor* Interactor
)
{
	if (bLocked)
	{
		const UHorrorInteractionComponent* Inventory =
			IsValid(Interactor)
			? Interactor->FindComponentByClass<
			UHorrorInteractionComponent
			>()
			: nullptr;

		if (Inventory &&
			!RequiredKeyID.IsNone() &&
			Inventory->HasKey(RequiredKeyID))
		{
			return NSLOCTEXT(
				"HorrorDoors",
				"UnlockDoorPrompt",
				"Unlock Door"
			);
		}

		return NSLOCTEXT(
			"HorrorDoors",
			"NeedKeyPrompt",
			"Need Key to Unlock"
		);
	}

	if (bTargetOpen && !bClosePending)
	{
		return NSLOCTEXT(
			"HorrorDoors",
			"CloseDoorPrompt",
			"Close Door"
		);
	}

	return NSLOCTEXT(
		"HorrorDoors",
		"OpenDoorPrompt",
		"Open Door"
	);
}

void AHorrorLockedDoor::UpdateNavigation()
{
	DoorMesh->SetCanEverAffectNavigation(bLocked);
}

bool AHorrorLockedDoor::IsLocked() const
{
	return bLocked;
}

bool AHorrorLockedDoor::IsFullyOpen() const
{
	return bTargetOpen &&
		FMath::IsNearlyEqual(
			CurrentAngle,
			OpenAngle,
			0.1f
		);
}

bool AHorrorLockedDoor::IsSwingOccupied() const
{
	if (!GetWorld())
	{
		return true;
	}

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_Pawn);

	FVector Center = DoorHinge->GetComponentLocation();
	Center.Z += SwingCenterZ;

	const FVector SafetyExtent(
		SwingRadius + ClosingSafetyMargin,
		SwingRadius + ClosingSafetyMargin,
		SwingHalfHeight + ClosingSafetyMargin
	);

	return GetWorld()->OverlapAnyTestByObjectType(
		Center,
		FQuat::Identity,
		Objects,
		FCollisionShape::MakeBox(SafetyExtent),
		Params
	);
}

void AHorrorLockedDoor::SetOpenTarget(bool bOpen)
{
	if (bTargetOpen == bOpen ||
		FMath::IsNearlyZero(OpenAngle))
	{
		return;
	}

	bTargetOpen = bOpen;
	TargetAngle = bOpen ? OpenAngle : 0.0f;

	if (!FMath::IsNearlyEqual(
		CurrentAngle,
		TargetAngle,
		0.01f
	))
	{
		USoundBase* SoundToPlay =
			bOpen
			? OpenSound.Get()
			: CloseSound.Get();

		if (IsValid(SoundToPlay))
		{
			const float Volume = bOpen
				? OpenSoundVolume
				: CloseSoundVolume;

			// Passing DoorSoundAttenuation makes the sound's audible
			// distance configurable per door in the Unreal Editor.
			UGameplayStatics::PlaySoundAtLocation(
				this,
				SoundToPlay,
				DoorHinge->GetComponentLocation(),
				FRotator::ZeroRotator,
				Volume,
				1.0f,
				0.0f,
				DoorSoundAttenuation.Get(),
				nullptr,
				this
			);
		}
	}

	SetActorTickEnabled(true);
}

bool AHorrorLockedDoor::RequestOpenForAI()
{
	if (bLocked || FMath::IsNearlyZero(OpenAngle))
	{
		return false;
	}

	bClosePending = false;
	SetOpenTarget(true);

	return true;
}

bool AHorrorLockedDoor::RequestCloseForAI()
{
	if (bLocked || FMath::IsNearlyZero(OpenAngle))
	{
		return false;
	}

	bClosePending = true;
	SetActorTickEnabled(true);

	return true;
}

void AHorrorLockedDoor::Interact_Implementation(
	AActor* Interactor
)
{
	if (!IsValid(Interactor))
	{
		return;
	}

	if (bLocked)
	{
		UHorrorInteractionComponent* Inventory =
			Interactor->FindComponentByClass<
			UHorrorInteractionComponent
			>();

		if (RequiredKeyID.IsNone() ||
			!Inventory ||
			!Inventory->HasKey(RequiredKeyID))
		{
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(
					-1,
					2.0f,
					FColor::Red,
					TEXT("Need the matching key to unlock this door.")
				);
			}

			return;
		}

		bLocked = false;
		UpdateNavigation();
	}

	if (bClosePending || !bTargetOpen)
	{
		RequestOpenForAI();
	}
	else
	{
		RequestCloseForAI();
	}
}

void AHorrorLockedDoor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bClosePending)
	{
		SetOpenTarget(IsSwingOccupied());
	}

	CurrentAngle = FMath::FInterpConstantTo(
		CurrentAngle,
		TargetAngle,
		DeltaTime,
		FMath::Max(OpenSpeed, 1.0f)
	);

	const bool bReachedTarget =
		FMath::IsNearlyEqual(
			CurrentAngle,
			TargetAngle,
			0.01f
		);

	if (bReachedTarget)
	{
		CurrentAngle = TargetAngle;
	}

	FRotator NewRotation = ClosedRotation;
	NewRotation.Yaw += CurrentAngle;

	DoorHinge->SetRelativeRotation(NewRotation);

	if (bReachedTarget && !bTargetOpen)
	{
		bClosePending = false;
	}

	if (bReachedTarget && !bClosePending)
	{
		SetActorTickEnabled(false);
	}
}

void AHorrorLockedDoor::CloseForNewDay()
{
	bTargetOpen = false;
	bClosePending = false;

	CurrentAngle = 0.0f;
	TargetAngle = 0.0f;

	DoorHinge->SetRelativeRotation(ClosedRotation);

	SetActorTickEnabled(false);

	// Preserve bLocked so an unlocked door remains unlocked.
	UpdateNavigation();
}
