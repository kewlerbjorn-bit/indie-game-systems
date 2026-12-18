#include "MainMonster.h"

#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"

#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"

#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Engine/World.h"

#include "ExpHorrorCharacter.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

#include "Haptics/HapticFeedbackEffect_Base.h"
#include "Haptics/HapticFeedbackEffect_Curve.h"

#include "DreadboundCaptureCoordinator.h"
#include "HorrorHidingSpot.h"
#include "HorrorLockedDoor.h"
#include "HorrorSaveSubsystem.h"

#include "Kismet/GameplayStatics.h"

#include "MonsterHearingComponent.h"

#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"

#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

AMainMonster::AMainMonster()
{
	// Default to the project's grab clip; dungeon and bench captures share it.
	static ConstructorHelpers::FObjectFinder<UAnimSequence> DefaultGrab(
		TEXT("/Game/HorrorGame/Animations/GrabAnimation.GrabAnimation"));
	if (DefaultGrab.Succeeded())
	{
		DungeonCatchSequence = DefaultGrab.Object;
	}

	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;

	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->bOrientRotationToMovement = true;
		Movement->RotationRate = FRotator(0.0f, 480.0f, 0.0f);
		Movement->MaxWalkSpeed = WalkSpeed;
	}

	HearingComponent =
		CreateDefaultSubobject<UMonsterHearingComponent>(
			TEXT("MonsterHearing")
		);

	VoiceComponent =
		CreateDefaultSubobject<UAudioComponent>(
			TEXT("VoiceComponent")
		);

	VoiceComponent->SetupAttachment(GetRootComponent());
	VoiceComponent->bAutoActivate = false;
}

void AMainMonster::SanitizeSettings()
{
	const auto ClampFinite = [](
		float Value,
		float Fallback,
		float Minimum,
		float Maximum
		)
		{
			if (!FMath::IsFinite(Value))
			{
				Value = Fallback;
			}

			return FMath::Clamp(Value, Minimum, Maximum);
		};

	WalkSpeed = ClampFinite(WalkSpeed, 150.0f, 0.0f, 20000.0f);
	ChaseSpeed = ClampFinite(ChaseSpeed, 400.0f, 0.0f, 20000.0f);
	AttackDistance = ClampFinite(AttackDistance, 120.0f, 0.0f, 100000.0f);
	AttackWindup = ClampFinite(AttackWindup, 0.6f, 0.0f, 3600.0f);
	AttackRangeLeeway = ClampFinite(AttackRangeLeeway, 1.35f, 1.0f, 10.0f);

	SightDistance = ClampFinite(SightDistance, 1500.0f, 0.0f, 1000000.0f);
	FieldOfView = ClampFinite(FieldOfView, 110.0f, 1.0f, 360.0f);
	ChaseFieldOfView = ClampFinite(ChaseFieldOfView, 160.0f, 1.0f, 360.0f);
	CloseAwarenessDistance = ClampFinite(
		CloseAwarenessDistance,
		200.0f,
		0.0f,
		1000000.0f
	);
	LoseSightDelay = ClampFinite(LoseSightDelay, 1.2f, 0.0f, 3600.0f);
	DetectionTime = ClampFinite(DetectionTime, 0.3f, 0.0f, 3600.0f);
	DetectionDecayTime = ClampFinite(DetectionDecayTime, 1.5f, 0.1f, 3600.0f);
	CrouchSightMultiplier = ClampFinite(CrouchSightMultiplier, 0.7f, 0.1f, 1.0f);

	PatrolWaitTime = ClampFinite(PatrolWaitTime, 2.0f, 0.0f, 3600.0f);
	PatrolTravelTimeout = ClampFinite(PatrolTravelTimeout, 15.0f, 0.1f, 3600.0f);
	PatrolWanderRadius = ClampFinite(PatrolWanderRadius, 1500.0f, 0.0f, 1000000.0f);
	SearchDuration = ClampFinite(SearchDuration, 10.0f, 0.0f, 3600.0f);
	SearchRadius = ClampFinite(SearchRadius, 500.0f, 0.0f, 1000000.0f);
	SearchTravelTimeout = ClampFinite(SearchTravelTimeout, 10.0f, 0.1f, 3600.0f);
	SearchLeadDistance = ClampFinite(SearchLeadDistance, 450.0f, 0.0f, 100000.0f);
	RememberedSpotSearchChance = ClampFinite(
		RememberedSpotSearchChance,
		0.35f,
		0.0f,
		1.0f
	);
	NoiseInvestigationThreshold = ClampFinite(
		NoiseInvestigationThreshold,
		0.1f,
		0.0f,
		1.0f
	);
	StalkDuration = ClampFinite(StalkDuration, 6.0f, 0.1f, 3600.0f);
	StalkCueCooldown = ClampFinite(StalkCueCooldown, 12.0f, 0.0f, 3600.0f);
	StalkAwarenessThreshold = ClampFinite(
		StalkAwarenessThreshold,
		0.25f,
		0.0f,
		1.0f
	);
	StalkMinTension = ClampFinite(StalkMinTension, 0.35f, 0.0f, 1.0f);

	DoorCheckDistance = ClampFinite(DoorCheckDistance, 160.0f, 0.0f, 100000.0f);
	DoorReactionDelay = ClampFinite(DoorReactionDelay, 0.4f, 0.0f, 60.0f);
	DoorWaitTimeout = ClampFinite(DoorWaitTimeout, 5.0f, 1.0f, 3600.0f);
	DoorPassThroughDistance = ClampFinite(
		DoorPassThroughDistance,
		220.0f,
		100.0f,
		100000.0f
	);
	DoorPassTimeout = ClampFinite(DoorPassTimeout, 5.0f, 1.0f, 3600.0f);
	StuckCheckTime = ClampFinite(StuckCheckTime, 2.0f, 1.0f, 3600.0f);

	WitnessMemoryTime = ClampFinite(WitnessMemoryTime, 0.35f, 0.0f, 60.0f);
	InspectDistance = ClampFinite(InspectDistance, 80.0f, 0.0f, 100000.0f);
	InspectDuration = ClampFinite(InspectDuration, 1.0f, 0.0f, 3600.0f);
	InspectTravelTimeout = ClampFinite(InspectTravelTimeout, 15.0f, 0.1f, 3600.0f);

	SpottedVoiceCooldown = ClampFinite(SpottedVoiceCooldown, 6.0f, 0.0f, 3600.0f);
	WalkFootstepInterval = ClampFinite(WalkFootstepInterval, 0.65f, 0.1f, 60.0f);
	ChaseFootstepInterval = ClampFinite(ChaseFootstepInterval, 0.35f, 0.1f, 60.0f);
	FootstepVolume = ClampFinite(FootstepVolume, 1.0f, 0.0f, 2.0f);
	VoiceMinInterval = ClampFinite(VoiceMinInterval, 4.0f, 0.0f, 3600.0f);
	VoiceMaxInterval = ClampFinite(VoiceMaxInterval, 10.0f, 0.0f, 3600.0f);
	if (VoiceMaxInterval < VoiceMinInterval)
	{
		Swap(VoiceMinInterval, VoiceMaxInterval);
	}

	TensionMaxDistance = ClampFinite(TensionMaxDistance, 1500.0f, 100.0f, 1000000.0f);
	HeartbeatMaxVolume = ClampFinite(HeartbeatMaxVolume, 1.0f, 0.0f, 2.0f);
	HeartbeatMinPitch = ClampFinite(HeartbeatMinPitch, 0.9f, 0.1f, 2.0f);
	HeartbeatMaxPitch = ClampFinite(HeartbeatMaxPitch, 1.4f, 0.1f, 2.0f);
	if (HeartbeatMaxPitch < HeartbeatMinPitch)
	{
		Swap(HeartbeatMinPitch, HeartbeatMaxPitch);
	}
	ChaseMinTension = ClampFinite(ChaseMinTension, 0.75f, 0.0f, 1.0f);
	TensionInterpSpeed = ClampFinite(TensionInterpSpeed, 2.0f, 0.1f, 100.0f);
	ChaseHapticInterval = ClampFinite(ChaseHapticInterval, 1.0f, 0.2f, 60.0f);
	HapticScale = ClampFinite(HapticScale, 1.0f, 0.0f, 2.0f);
}

void AMainMonster::BeginPlay()
{
	Super::BeginPlay();
	SanitizeSettings();

	DayStartTransform = GetActorTransform();

	if (GetMesh())
	{
		DayStartAnimClass = GetMesh()->GetAnimClass();
	}

	PlayerTarget = UGameplayStatics::GetPlayerPawn(this, 0);

	SetActorTickInterval(0.1f);

	State = EMainMonsterState::Disabled;
	LastSeenAt = -1000.0f;
	ProgressLocation = GetActorLocation();

	VoiceTimer = FMath::FRandRange(VoiceMinInterval, VoiceMaxInterval);

	if (IsValid(VoiceComponent) && IsValid(AudioAttenuation))
	{
		VoiceComponent->AttenuationSettings = AudioAttenuation;
	}

	// Build default vibrations in C++ when no asset is assigned.
	if (!SpottedHaptic)
	{
		SpottedHaptic = MakeHapticCurve(0.4f, 1.0f);
	}

	if (!ChaseHaptic)
	{
		ChaseHaptic = MakeHapticCurve(0.2f, 0.8f);
	}

	if (!DeathHaptic)
	{
		DeathHaptic = MakeHapticCurve(1.2f, 1.0f);
	}

	ApplySelectedDifficulty();
	SetMonsterEnabled(bStartEnabled);
}

// AUDIO

void AMainMonster::StopFootstepAudio()
{
	if (IsValid(ActiveFootstepAudio))
	{
		ActiveFootstepAudio->Stop();
		ActiveFootstepAudio = nullptr;
	}
}

void AMainMonster::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopFootstepAudio();
	StopHeartbeat();
	HeartbeatComponent = nullptr;

	if (IsValid(VoiceComponent) && VoiceComponent->IsPlaying())
	{
		VoiceComponent->Stop();
	}

	Super::EndPlay(EndPlayReason);
}

UHapticFeedbackEffect_Base* AMainMonster::MakeHapticCurve(
	float Duration,
	float Amplitude
)
{
	UHapticFeedbackEffect_Curve* Effect =
		NewObject<UHapticFeedbackEffect_Curve>(this);

	if (!Effect)
	{
		return nullptr;
	}

	Duration = FMath::Max(Duration, 0.05f);
	Amplitude = FMath::Clamp(Amplitude, 0.0f, 1.0f);

	if (FRichCurve* AmplitudeCurve =
		Effect->HapticDetails.Amplitude.GetRichCurve())
	{
		AmplitudeCurve->AddKey(0.0f, Amplitude);
		AmplitudeCurve->AddKey(Duration * 0.9f, Amplitude);
		AmplitudeCurve->AddKey(Duration, 0.0f);
	}

	if (FRichCurve* FrequencyCurve =
		Effect->HapticDetails.Frequency.GetRichCurve())
	{
		FrequencyCurve->AddKey(0.0f, 1.0f);
		FrequencyCurve->AddKey(Duration, 1.0f);
	}

	return Effect;
}

void AMainMonster::StopHeartbeat()
{
	if (IsValid(HeartbeatComponent))
	{
		HeartbeatComponent->Stop();
	}
}

void AMainMonster::PlayHaptic(UHapticFeedbackEffect_Base* Effect)
{
	if (!bHapticsEnabled || !IsValid(Effect))
	{
		return;
	}

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->PlayHapticEffect(
			Effect,
			EControllerHand::Left,
			HapticScale,
			false
		);
	}
}

void AMainMonster::UpdateTension(float DeltaTime)
{
	UWorld* World = GetWorld();

	if (!World)
	{
		return;
	}

	const bool bActive =
		State != EMainMonsterState::Disabled && !bPlayerCaught;

	float Target = 0.0f;

	if (bActive && PlayerTarget.IsValid())
	{
		const float Distance = FVector::Dist(
			GetActorLocation(),
			PlayerTarget->GetActorLocation()
		);

		const float Closeness = FMath::Clamp(
			1.0f - Distance / FMath::Max(TensionMaxDistance, 100.0f),
			0.0f,
			1.0f
		);

		// Squared so it stays quiet far away and ramps up fast when close.
		Target = Closeness * Closeness;

		if (State == EMainMonsterState::Chase
			|| State == EMainMonsterState::Attack
			|| State == EMainMonsterState::InspectHidingSpot)
		{
			Target = FMath::Max(Target, ChaseMinTension);
		}
		else if (State == EMainMonsterState::Stalk)
		{
			Target = FMath::Max(Target, StalkMinTension);
		}
	}

	CurrentTension = FMath::FInterpTo(
		CurrentTension,
		Target,
		DeltaTime,
		FMath::Max(TensionInterpSpeed, 0.1f)
	);

	if (!bActive && CurrentTension < 0.05f)
	{
		CurrentTension = 0.0f;
	}

	// HEARTBEAT (2D, plays on the player's ears)

	if (IsValid(HeartbeatSound))
	{
		if (CurrentTension > 0.03f)
		{
			if (!IsValid(HeartbeatComponent))
			{
				HeartbeatComponent = UGameplayStatics::SpawnSound2D(
					this,
					HeartbeatSound,
					0.0f,
					1.0f,
					0.0f,
					nullptr,
					false,
					false
				);
			}

			if (IsValid(HeartbeatComponent))
			{
				HeartbeatComponent->SetVolumeMultiplier(
					CurrentTension * HeartbeatMaxVolume
				);

				HeartbeatComponent->SetPitchMultiplier(
					FMath::Lerp(
						HeartbeatMinPitch,
						HeartbeatMaxPitch,
						CurrentTension
					)
				);

				if (!HeartbeatComponent->IsPlaying())
				{
					HeartbeatComponent->Play();
				}
			}
		}
		else if (IsValid(HeartbeatComponent)
			&& HeartbeatComponent->IsPlaying())
		{
			HeartbeatComponent->Stop();
		}
	}

	// CHASE HAPTIC PULSES

	if (bActive && State == EMainMonsterState::Chase)
	{
		const float Now = World->GetTimeSeconds();

		if (Now >= NextChaseHapticAt)
		{
			PlayHaptic(ChaseHaptic);

			NextChaseHapticAt =
				Now + FMath::Lerp(
					ChaseHapticInterval,
					ChaseHapticInterval * 0.5f,
					CurrentTension
				);
		}
	}
}

USoundBase* AMainMonster::SelectRandomSound(
	const TArray<TObjectPtr<USoundBase>>& Sounds,
	int32& LastIndex
)
{
	TArray<int32> ValidIndices;
	ValidIndices.Reserve(Sounds.Num());

	for (int32 Index = 0; Index < Sounds.Num(); ++Index)
	{
		if (IsValid(Sounds[Index].Get()))
		{
			ValidIndices.Add(Index);
		}
	}

	if (ValidIndices.Num() == 0)
	{
		return nullptr;
	}

	if (ValidIndices.Num() > 1)
	{
		ValidIndices.Remove(LastIndex);
	}

	const int32 SelectedIndex =
		ValidIndices[FMath::RandRange(0, ValidIndices.Num() - 1)];

	LastIndex = SelectedIndex;
	return Sounds[SelectedIndex].Get();
}

void AMainMonster::PlaySpottedVoiceLine()
{
	UWorld* World = GetWorld();

	if (!World
		|| !IsValid(VoiceComponent)
		|| SpottedVoiceLines.Num() == 0
		|| bPlayerCaught)
	{
		return;
	}

	const float Now = World->GetTimeSeconds();

	if (Now - LastSpottedVoiceAt < SpottedVoiceCooldown)
	{
		return;
	}

	USoundBase* Line = SelectRandomSound(
		SpottedVoiceLines,
		LastSpottedVoiceIndex
	);

	if (!IsValid(Line))
	{
		return;
	}

	LastSpottedVoiceAt = Now;

	// Spotting the player interrupts any random voiceline.
	VoiceComponent->Stop();
	VoiceComponent->SetSound(Line);
	VoiceComponent->Play();

	// Delay the next random voiceline so it does not talk over this one.
	VoiceTimer = FMath::FRandRange(
		FMath::Min(VoiceMinInterval, VoiceMaxInterval),
		FMath::Max(VoiceMinInterval, VoiceMaxInterval)
	);
}

void AMainMonster::PlayStalkCue()
{
	UWorld* World = GetWorld();
	if (!World
		|| !IsValid(VoiceComponent)
		|| StalkCueSounds.Num() == 0
		|| bPlayerCaught)
	{
		return;
	}

	const float Now = World->GetTimeSeconds();
	if (Now - LastStalkCueAt < StalkCueCooldown)
	{
		return;
	}

	USoundBase* Cue = SelectRandomSound(StalkCueSounds, LastStalkCueIndex);
	if (!IsValid(Cue))
	{
		return;
	}

	LastStalkCueAt = Now;
	VoiceComponent->Stop();
	VoiceComponent->SetSound(Cue);
	VoiceComponent->Play();

	VoiceTimer = FMath::FRandRange(
		FMath::Min(VoiceMinInterval, VoiceMaxInterval),
		FMath::Max(VoiceMinInterval, VoiceMaxInterval)
	);
}

void AMainMonster::UpdateMonsterAudio(float DeltaTime)
{
	const UCharacterMovementComponent* Movement = GetCharacterMovement();

	const bool bCanMove =
		State != EMainMonsterState::Disabled
		&& State != EMainMonsterState::Attack
		&& !bPlayerCaught
		&& !bSuspicious;

	const bool bMovingOnGround =
		bCanMove
		&& Movement
		&& Movement->IsMovingOnGround()
		&& Movement->Velocity.Size2D() > 15.0f;

	// Same behaviour as the player: footsteps only while walking,
	// and the sound is cut off the moment the monster stops.
	if (!bMovingOnGround || !GetWorld())
	{
		StopFootstepAudio();
		FootstepTimer = 0.0f;

		if ((State == EMainMonsterState::Disabled || bPlayerCaught)
			&& IsValid(VoiceComponent)
			&& VoiceComponent->IsPlaying())
		{
			VoiceComponent->Stop();
		}
		return;
	}

	const bool bRunning =
		State == EMainMonsterState::Chase
		|| State == EMainMonsterState::InspectHidingSpot;

	const float Interval = FMath::Max(
		bRunning ? ChaseFootstepInterval : WalkFootstepInterval,
		0.1f
	);

	FootstepTimer += DeltaTime;

	if (FootstepTimer >= Interval)
	{
		FootstepTimer = FMath::Fmod(FootstepTimer, Interval);

		if (FootstepSounds.Num() > 0)
		{
			int32 UnusedLastIndex = INDEX_NONE;
			USoundBase* Step = SelectRandomSound(
				FootstepSounds,
				UnusedLastIndex
			);

			if (IsValid(Step))
			{
				// Replace the previous step so sounds never stack.
				StopFootstepAudio();
				const float SafeTension = FMath::Clamp(CurrentTension, 0.0f, 1.0f);
				const float ProximityVolume = FMath::Lerp(0.75f, 1.2f, SafeTension);
				const float ProximityPitch = FMath::Lerp(0.97f, 1.03f, SafeTension);

				ActiveFootstepAudio =
					UGameplayStatics::SpawnSoundAttached(
						Step,
						GetRootComponent(),
						NAME_None,
						FVector::ZeroVector,
						FRotator::ZeroRotator,
						EAttachLocation::KeepRelativeOffset,
						true,
						FMath::Clamp(FootstepVolume * ProximityVolume, 0.0f, 2.0f),
						FMath::FRandRange(0.95f, 1.05f) * ProximityPitch,
						0.0f,
						AudioAttenuation,
						nullptr,
						true
					);
			}
		}
	}

	// Random voicelines while moving: no overlap, no immediate repeat.
	VoiceTimer -= DeltaTime;

	if (VoiceTimer <= 0.0f
		&& VoiceLines.Num() > 0
		&& IsValid(VoiceComponent)
		&& !VoiceComponent->IsPlaying())
	{
		if (USoundBase* Line = SelectRandomSound(VoiceLines, LastVoiceIndex))
		{
			VoiceComponent->SetSound(Line);
			VoiceComponent->Play();
		}

		VoiceTimer =
			FMath::FRandRange(
				FMath::Min(VoiceMinInterval, VoiceMaxInterval),
				FMath::Max(VoiceMinInterval, VoiceMaxInterval)
			);
	}
}

// DIFFICULTY

void AMainMonster::CacheDifficultyBaseline()
{
	if (bDifficultyBaselineCached)
	{
		return;
	}

	// Capture the values configured on this Blueprint/placed actor.
	BaseWalkSpeed = WalkSpeed;
	BaseChaseSpeed = ChaseSpeed;
	BaseSightDistance = SightDistance;
	BaseAttackWindup = AttackWindup;
	BaseSearchDuration = SearchDuration;

	bDifficultyBaselineCached = true;
}

void AMainMonster::ApplySelectedDifficulty()
{
	UGameInstance* Instance = GetGameInstance();

	if (Instance)
	{
		UHorrorSaveSubsystem* SaveSystem =
			Instance->GetSubsystem<UHorrorSaveSubsystem>();

		if (SaveSystem)
		{
			ApplyDifficulty(SaveSystem->GetDifficulty());
			return;
		}
	}

	ApplyDifficulty(EHorrorDifficulty::Normal);
}

void AMainMonster::ApplyDifficulty(
	EHorrorDifficulty NewDifficulty
)
{
	SanitizeSettings();
	CacheDifficultyBaseline();

	float SpeedMultiplier = 1.0f;
	float SightMultiplier = 1.0f;
	float WindupMultiplier = 1.0f;
	float SearchMultiplier = 1.0f;
	float DetectionMultiplier = 1.0f;

	switch (NewDifficulty)
	{
	case EHorrorDifficulty::Easy:
		SpeedMultiplier = 0.8f;
		SightMultiplier = 0.75f;
		WindupMultiplier = 1.3f;
		SearchMultiplier = 0.7f;
		DetectionMultiplier = 1.5f;
		break;

	case EHorrorDifficulty::Hard:
		SpeedMultiplier = 1.15f;
		SightMultiplier = 1.2f;
		WindupMultiplier = 0.75f;
		SearchMultiplier = 1.3f;
		DetectionMultiplier = 0.6f;
		break;

	case EHorrorDifficulty::Normal:
		break;

	default:
		NewDifficulty = EHorrorDifficulty::Normal;
		break;
	}

	CurrentDifficulty = NewDifficulty;

	// Always calculate from the baseline, preventing stacked multipliers.
	WalkSpeed = BaseWalkSpeed * SpeedMultiplier;
	ChaseSpeed = BaseChaseSpeed * SpeedMultiplier;

	SightDistance = BaseSightDistance * SightMultiplier;
	AttackWindup = BaseAttackWindup * WindupMultiplier;
	SearchDuration = BaseSearchDuration * SearchMultiplier;

	EffectiveDetectionTime =
		FMath::Max(DetectionTime, 0.0f) * DetectionMultiplier;

	if (State == EMainMonsterState::Chase
		|| State == EMainMonsterState::InspectHidingSpot)
	{
		SetChasing();
	}
	else
	{
		SetWalking();
	}
}

// ACTIVATION AND STATES

AAIController* AMainMonster::GetMonsterController() const
{
	return Cast<AAIController>(GetController());
}

void AMainMonster::SetWalking()
{
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = FMath::IsFinite(WalkSpeed)
			? FMath::Max(WalkSpeed, 0.0f)
			: 150.0f;
	}
}

void AMainMonster::SetChasing()
{
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = FMath::IsFinite(ChaseSpeed)
			? FMath::Max(ChaseSpeed, 0.0f)
			: 400.0f;
	}
}

void AMainMonster::SetMonsterEnabled(bool bEnabled)
{
	if (bEnabled && bPlayerCaught)
	{
		return;
	}

	if (!bEnabled)
	{
		ClearDoor();
		WitnessedSpot.Reset();

		InspectionStartedAt = -1.0f;
		LastSeenAt = -1000.0f;

		Awareness = 0.0f;
		bSuspicious = false;

		if (AAIController* AI = GetMonsterController())
		{
			AI->StopMovement();
			AI->ClearFocus(EAIFocusPriority::Gameplay);
		}

		if (UCharacterMovementComponent* Movement = GetCharacterMovement())
		{
			Movement->StopMovementImmediately();
		}
	}

	ChangeState(
		bEnabled
		? EMainMonsterState::Patrol
		: EMainMonsterState::Disabled
	);
}

void AMainMonster::ChangeState(EMainMonsterState NewState)
{
	if (State == NewState)
	{
		return;
	}

	UWorld* World = GetWorld();

	if (!World)
	{
		return;
	}

	const EMainMonsterState OldState = State;

	if (OldState == EMainMonsterState::InspectHidingSpot)
	{
		WitnessedSpot.Reset();
		InspectionStartedAt = -1.0f;
	}

	FalseDeparturePhase = EFalseDeparturePhase::None;
	if (NewState == EMainMonsterState::Search)
	{
		bTriedFalseDeparture = false;
	}
	State = NewState;
	StateStartedAt = World->GetTimeSeconds();

	NextMoveAt = 0.0f;
	StuckRetries = 0;
	MoveFailCount = 0;
	DoorAttempts = 0;
	NextProgressCheckAt = 0.0f;

	if (AAIController* AI = GetMonsterController())
	{
		AI->StopMovement();
		AI->ClearFocus(EAIFocusPriority::Gameplay);
	}
	bHasMoveGoal = false;

	switch (State)
	{
	case EMainMonsterState::Patrol:
		SetWalking();
		SearchHidingSpot.Reset();
		bWaitingAtPatrol = false;
		bHasWanderDestination = false;
		bSearchingArea = false;
		bSearchWaiting = false;
		bHasSearchLead = false;
		break;

	case EMainMonsterState::Chase:
		HuntReliefUntil = -1000.0f;
		SetChasing();
		SearchHidingSpot.Reset();
		bWaitingAtPatrol = false;
		bHasWanderDestination = false;
		bSearchingArea = false;
		bSearchWaiting = false;
		bHasSearchLead = false;

		// Spotted the player (not just resuming a chase after an attack).
		if (OldState != EMainMonsterState::Attack)
		{
			PlaySpottedVoiceLine();
			PlayHaptic(SpottedHaptic);

			NextChaseHapticAt = World->GetTimeSeconds() + 0.6f;
		}
		break;

	case EMainMonsterState::Search:
	{
		SetWalking();
		SearchHidingSpot.Reset();
		LastNoiseStrength = 0.5f;
		bWaitingAtPatrol = false;
		bHasWanderDestination = false;

		bSearchingArea = false;
		bSearchWaiting = false;
		bHasSearchLead = false;

		SearchDestination = LastSeenLocation;
		VisitedSearchPoints.Reset();

		// If we just lost a moving player, check ahead of their
		// heading first instead of only where they were last seen.
		if (OldState == EMainMonsterState::Chase
			&& LastSeenVelocity.SizeSquared2D() > FMath::Square(50.0f))
		{
			const FVector Heading = LastSeenVelocity.GetSafeNormal2D();

			FVector Lead;

			if (ProjectToNavigation(
				LastSeenLocation + Heading * SearchLeadDistance,
				Lead,
				FVector(200.0f, 200.0f, 300.0f)
			))
			{
				SearchLeadPoint = Lead;
				bHasSearchLead = true;
			}
		}
		break;
	}

	case EMainMonsterState::InspectHidingSpot:
		SetChasing();
		SearchHidingSpot.Reset();
		bWaitingAtPatrol = false;
		bHasWanderDestination = false;
		bSearchingArea = false;
		bSearchWaiting = false;
		bHasSearchLead = false;
		InspectionStartedAt = -1.0f;
		break;

	case EMainMonsterState::Stalk:
		SetWalking();
		SearchHidingSpot.Reset();
		bWaitingAtPatrol = false;
		bHasWanderDestination = false;
		bSearchingArea = false;
		bSearchWaiting = false;
		bHasSearchLead = false;
		PlayStalkCue();
		break;

	case EMainMonsterState::Attack:
	{
		ClearDoor();

		if (UCharacterMovementComponent* Movement = GetCharacterMovement())
		{
			Movement->StopMovementImmediately();
		}

		if (PlayerTarget.IsValid())
		{
			FVector Direction =
				PlayerTarget->GetActorLocation()
				- GetActorLocation();

			Direction.Z = 0.0f;

			if (!Direction.IsNearlyZero())
			{
				SetActorRotation(Direction.Rotation());
			}
		}

		OnAttackStarted();
		break;
	}

	case EMainMonsterState::Disabled:
		ClearDoor();
		WitnessedSpot.Reset();
		SearchHidingSpot.Reset();

		Awareness = 0.0f;
		bSuspicious = false;
		bWaitingAtPatrol = false;
		bSearchingArea = false;
		bSearchWaiting = false;
		bHasSearchLead = false;
		bHasWanderDestination = false;

		if (UCharacterMovementComponent* Movement = GetCharacterMovement())
		{
			Movement->StopMovementImmediately();
		}
		break;

	default:
		break;
	}
}

// NAVIGATION HELPERS

bool AMainMonster::ProjectToNavigation(
	const FVector& Input,
	FVector& Output,
	const FVector& Extent
) const
{
	if (Input.ContainsNaN() || !GetWorld())
	{
		return false;
	}

	UNavigationSystemV1* Navigation =
		FNavigationSystem::GetCurrent<UNavigationSystemV1>(
			GetWorld()
		);

	if (!Navigation)
	{
		return false;
	}

	FNavLocation Projected;

	if (!Navigation->ProjectPointToNavigation(Input, Projected, Extent))
	{
		return false;
	}

	Output = Projected.Location;
	return true;
}

bool AMainMonster::PickRandomNavPoint(
	const FVector& Origin,
	float Radius,
	FVector& Output
) const
{
	if (Origin.ContainsNaN() || !GetWorld())
	{
		return false;
	}

	UNavigationSystemV1* Navigation =
		FNavigationSystem::GetCurrent<UNavigationSystemV1>(
			GetWorld()
		);

	if (!Navigation)
	{
		return false;
	}

	// The origin can sit off the navmesh (player centre, noise point),
	// so try to snap it first.
	FVector SafeOrigin = Origin;

	FVector Snapped;

	if (ProjectToNavigation(
		Origin,
		Snapped,
		FVector(300.0f, 300.0f, 500.0f)
	))
	{
		SafeOrigin = Snapped;
	}

	FNavLocation Point;

	if (!Navigation->GetRandomReachablePointInRadius(
		SafeOrigin,
		FMath::Max(Radius, 50.0f),
		Point
	))
	{
		return false;
	}

	Output = Point.Location;
	return true;
}

// HEARING

bool AMainMonster::InvestigateNoise(
	const FVector& NoiseLocation,
	float NoiseStrength,
	AActor* NoiseSource
)
{
	UWorld* World = GetWorld();
	const float SafeNoiseStrength = FMath::IsFinite(NoiseStrength)
		? FMath::Clamp(NoiseStrength, 0.0f, 1.0f)
		: 1.0f;
	const float SafeNoiseThreshold = FMath::IsFinite(NoiseInvestigationThreshold)
		? FMath::Clamp(NoiseInvestigationThreshold, 0.0f, 1.0f)
		: 0.1f;

	if (!World
		|| !GetMonsterController()
		|| bPlayerCaught
		|| NoiseSource == this
		|| SafeNoiseStrength < SafeNoiseThreshold
		|| NoiseLocation.ContainsNaN())
	{
		return false;
	}

	if (State != EMainMonsterState::Patrol
		&& State != EMainMonsterState::Search
		&& State != EMainMonsterState::Stalk)
	{
		return false;
	}

	const float Now = World->GetTimeSeconds();
	if (bUseHuntPacing && State == EMainMonsterState::Patrol && Now < HuntReliefUntil
		&& SafeNoiseStrength < FMath::Clamp(HuntReliefNoiseThreshold, 0.0f, 1.0f))
	{
		return false;
	}

	// Repeated footstep reports should not restart the same investigation.
	if (State == EMainMonsterState::Search && Now - LastNoiseRetargetAt < 0.65f
		&& SafeNoiseStrength < LastNoiseStrength + 0.20f)
	{
		return false;
	}

	// A quiet, nearby repeat doesn't erase the current route or search history.
	if (State == EMainMonsterState::Search && Now - LastNoiseRetargetAt < 2.0f
		&& FVector::DistSquared2D(NoiseLocation, LastSeenLocation) < FMath::Square(170.0)
		&& SafeNoiseStrength <= LastNoiseStrength)
	{
		return false;
	}

	if (!PlayerTarget.IsValid())
	{
		PlayerTarget = UGameplayStatics::GetPlayerPawn(this, 0);
	}

	if (PlayerTarget.IsValid())
	{
		UDreadboundCaptureCoordinator* GameOver =
			PlayerTarget->FindComponentByClass<
			UDreadboundCaptureCoordinator
			>();

		if (GameOver && GameOver->IsGameOver())
		{
			return false;
		}
	}

	if (CanSeePlayer())
	{
		return false;
	}

	FVector ProjectedLocation;

	if (!ProjectToNavigation(
		NoiseLocation,
		ProjectedLocation,
		FVector(150.0f, 150.0f, 300.0f)
	))
	{
		return false;
	}

	ClearDoor();

	LastSeenLocation = ProjectedLocation;
	LastSeenVelocity = FVector::ZeroVector;

	ChangeState(EMainMonsterState::Search);
	LastNoiseStrength = SafeNoiseStrength;
	LastNoiseRetargetAt = Now;
	FalseDeparturePhase = EFalseDeparturePhase::None;

	// ChangeState returns early when already searching, so reset
	// the search bookkeeping explicitly as well.
	StateStartedAt = World->GetTimeSeconds();
	NextMoveAt = 0.0f;
	MoveFailCount = 0;
	StuckRetries = 0;

	bSearchingArea = false;
	bSearchWaiting = false;
	bHasSearchLead = false;

	VisitedSearchPoints.Reset();

	SearchDestination = LastSeenLocation;
	SearchEndAt = 0.0f;
	SearchPointStartedAt = 0.0f;
	SearchWaitUntil = 0.0f;

	if (AAIController* AI = GetMonsterController())
	{
		AI->StopMovement();
		AI->ClearFocus(EAIFocusPriority::Gameplay);
	}

	SetWalking();
	return true;
}

// VISION

bool AMainMonster::IsPlayerHidden() const
{
	const APawn* Player = PlayerTarget.Get();

	if (!IsValid(Player))
	{
		return false;
	}

	const AExpHorrorCharacter* HorrorPlayer =
		Cast<AExpHorrorCharacter>(Player);

	return Player->ActorHasTag(HiddenPlayerTag)
		|| (HorrorPlayer && HorrorPlayer->IsHiding());
}

float AMainMonster::GetEffectiveSightDistance() const
{
	float Distance = FMath::IsFinite(SightDistance)
		? FMath::Clamp(SightDistance, 0.0f, 1000000.0f)
		: 0.0f;

	// Crouching makes the player harder to spot.
	if (const ACharacter* PlayerCharacter =
		Cast<ACharacter>(PlayerTarget.Get()))
	{
		if (PlayerCharacter->bIsCrouched)
		{
			const float CrouchMultiplier = FMath::IsFinite(CrouchSightMultiplier)
				? FMath::Clamp(CrouchSightMultiplier, 0.1f, 1.0f)
				: 0.7f;
			Distance *= CrouchMultiplier;
		}
	}

	return Distance;
}

bool AMainMonster::CanSeePlayer() const
{
	const AAIController* AI = GetMonsterController();
	const APawn* Player = PlayerTarget.Get();

	if (!AI || !IsValid(Player) || IsPlayerHidden())
	{
		return false;
	}

	const FVector Offset =
		Player->GetActorLocation() - GetActorLocation();

	const float DistanceSquared = Offset.SizeSquared();

	const float SafeCloseDistance = FMath::IsFinite(CloseAwarenessDistance)
		? FMath::Clamp(CloseAwarenessDistance, 0.0f, 1000000.0f)
		: 0.0f;
	const bool bClose = DistanceSquared <= FMath::Square(SafeCloseDistance);

	if (!bClose
		&& DistanceSquared > FMath::Square(GetEffectiveSightDistance()))
	{
		return false;
	}

	if (!bClose)
	{
		const float CurrentFOV =
			State == EMainMonsterState::Chase
			? ChaseFieldOfView
			: FieldOfView;

		const float MinimumDot = FMath::Cos(
			FMath::DegreesToRadians(
				FMath::Clamp(CurrentFOV, 1.0f, 360.0f) * 0.5f
			)
		);

		const FVector Direction = Offset.GetSafeNormal2D();

		if (!Direction.IsNearlyZero()
			&& FVector::DotProduct(
				GetActorForwardVector(),
				Direction
			) < MinimumDot)
		{
			return false;
		}
	}

	return AI->LineOfSightTo(Player);
}

bool AMainMonster::UpdateAwareness(bool bSeen, float DeltaTime)
{
	// Instant detection when disabled in settings, or once already
	// chasing (no point in re-noticing a player we are hunting).
	if (EffectiveDetectionTime <= KINDA_SMALL_NUMBER
		|| State == EMainMonsterState::Chase)
	{
		Awareness = bSeen ? 1.0f : 0.0f;
		return bSeen;
	}

	const APawn* Player = PlayerTarget.Get();

	if (bSeen && IsValid(Player))
	{
		const float Distance = FVector::Dist(
			GetActorLocation(),
			Player->GetActorLocation()
		);

		// Standing right next to the monster is never "unnoticed".
		if (Distance <= CloseAwarenessDistance)
		{
			Awareness = 1.0f;
			return true;
		}

		const float Sight = FMath::Max(GetEffectiveSightDistance(), 1.0f);

		const float Closeness =
			FMath::Clamp(1.0f - Distance / Sight, 0.0f, 1.0f);

		// Closer = faster, up to 3x.
		const float Rate =
			(1.0f + Closeness * 2.0f) / EffectiveDetectionTime;

		Awareness = FMath::Min(Awareness + Rate * DeltaTime, 1.0f);
	}
	else
	{
		Awareness = FMath::Max(
			Awareness - DeltaTime / FMath::Max(DetectionDecayTime, 0.1f),
			0.0f
		);
	}

	return Awareness >= 1.0f;
}

bool AMainMonster::CanReachPlayerForAttack(float RangeScale) const
{
	const AAIController* AI = GetMonsterController();
	const APawn* Player = PlayerTarget.Get();

	if (!AI || !IsValid(Player) || IsPlayerHidden())
	{
		return false;
	}

	const float SafeAttackDistance = FMath::IsFinite(AttackDistance)
		? FMath::Clamp(AttackDistance, 0.0f, 100000.0f)
		: 0.0f;
	const float SafeRangeScale = FMath::IsFinite(RangeScale)
		? FMath::Clamp(RangeScale, 1.0f, 10.0f)
		: 1.0f;

	return FVector::DistSquared(
		GetActorLocation(),
		Player->GetActorLocation()
	) <= FMath::Square(SafeAttackDistance * SafeRangeScale)
		&& AI->LineOfSightTo(Player);
}

// HIDING

bool AMainMonster::CanSeeHidingEntrance(
	AHorrorHidingSpot* Spot,
	AExpHorrorCharacter* Player
) const
{
	if (!IsValid(Spot) || !IsValid(Player) || !GetWorld())
	{
		return false;
	}

	const FVector Entrance = Spot->GetEntranceLocation();
	const FVector Offset = Entrance - GetActorLocation();

	const float DistanceSquared = Offset.SizeSquared();

	const float SafeCloseDistance = FMath::IsFinite(CloseAwarenessDistance)
		? FMath::Clamp(CloseAwarenessDistance, 0.0f, 1000000.0f)
		: 0.0f;
	const bool bClose = DistanceSquared <= FMath::Square(SafeCloseDistance);

	if (!bClose
		&& DistanceSquared > FMath::Square(GetEffectiveSightDistance()))
	{
		return false;
	}

	if (!bClose)
	{
		const float CurrentFOV =
			(State == EMainMonsterState::Chase
				|| State == EMainMonsterState::Attack)
			? ChaseFieldOfView
			: FieldOfView;

		const float MinimumDot = FMath::Cos(
			FMath::DegreesToRadians(
				FMath::Clamp(CurrentFOV, 1.0f, 360.0f) * 0.5f
			)
		);

		const FVector Direction = Offset.GetSafeNormal2D();

		if (!Direction.IsNearlyZero()
			&& FVector::DotProduct(
				GetActorForwardVector(),
				Direction
			) < MinimumDot)
		{
			return false;
		}
	}

	FVector EyeLocation;
	FRotator EyeRotation;

	GetActorEyesViewPoint(EyeLocation, EyeRotation);

	FCollisionQueryParams Params;

	Params.AddIgnoredActor(this);
	Params.AddIgnoredActor(Player);
	Params.AddIgnoredActor(Spot);

	FHitResult Hit;

	return !GetWorld()->LineTraceSingleByChannel(
		Hit,
		EyeLocation,
		Entrance,
		ECC_Visibility,
		Params
	);
}

void AMainMonster::NotifyPlayerEnteredHiding(
	AHorrorHidingSpot* Spot,
	AExpHorrorCharacter* Player
)
{
	UWorld* World = GetWorld();

	if (!World
		|| !IsValid(Spot)
		|| !IsValid(Player)
		|| !GetMonsterController()
		|| bPlayerCaught
		|| State == EMainMonsterState::Disabled)
	{
		return;
	}

	if (PlayerTarget.Get() != Player)
	{
		return;
	}

	const float Now = World->GetTimeSeconds();

	if (Now - LastSeenAt > WitnessMemoryTime)
	{
		return;
	}

	if (!CanSeeHidingEntrance(Spot, Player))
	{
		return;
	}

	if (!Spot->GetFName().IsNone())
	{
		RememberedHidingSpotNames.AddUnique(Spot->GetFName());
	}

	ClearDoor();

	ChangeState(EMainMonsterState::InspectHidingSpot);

	WitnessedSpot = Spot;
	LastSeenLocation = Spot->GetEntranceLocation();
	LastSeenVelocity = FVector::ZeroVector;

	Awareness = 1.0f;
	bSuspicious = false;

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("MainMonster: Witnessed entry into %s."),
		*Spot->GetName()
	);
}

void AMainMonster::UpdateHidingInspection(float Now)
{
	AHorrorHidingSpot* Spot = WitnessedSpot.Get();
	AAIController* AI = GetMonsterController();

	if (!AI)
	{
		return;
	}

	if (!IsValid(Spot)
		|| Spot->IsAvailable()
		|| !IsPlayerHidden())
	{
		ChangeState(EMainMonsterState::Search);
		return;
	}

	const FVector InspectLocation = Spot->GetInspectLocation();

	const bool bCloseEnough = FVector::Dist2D(
		GetActorLocation(),
		InspectLocation
	) <= InspectDistance;

	const float FeetZ =
		GetActorLocation().Z
		- GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	const bool bSameHeight =
		FMath::Abs(FeetZ - InspectLocation.Z) <= 120.0f;

	if (!bCloseEnough || !bSameHeight)
	{
		InspectionStartedAt = -1.0f;

		if (Now - StateStartedAt >= InspectTravelTimeout)
		{
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("MainMonster: Cannot reach InspectPoint for %s."),
				*Spot->GetName()
			);

			ChangeState(EMainMonsterState::Search);
			return;
		}

		MoveTowards(InspectLocation, Now);
		return;
	}

	const FVector StandingPoint =
		InspectLocation + FVector(
			0.0f,
			0.0f,
			GetCapsuleComponent()->GetScaledCapsuleHalfHeight()
		);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	// The hiding furniture itself must never block its own inspection.
	Params.AddIgnoredActor(Spot);

	if (PlayerTarget.IsValid())
	{
		Params.AddIgnoredActor(PlayerTarget.Get());
	}

	FHitResult Hit;

	if (GetWorld()->LineTraceSingleByChannel(
		Hit,
		GetActorLocation(),
		StandingPoint,
		ECC_Visibility,
		Params
	))
	{
		InspectionStartedAt = -1.0f;

		if (Now - StateStartedAt >= InspectTravelTimeout)
		{
			ChangeState(EMainMonsterState::Search);
		}
		else
		{
			MoveTowards(InspectLocation, Now);
		}
		return;
	}

	AI->StopMovement();

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
	}

	FVector Direction =
		Spot->GetEntranceLocation() - GetActorLocation();

	Direction.Z = 0.0f;

	if (!Direction.IsNearlyZero())
	{
		SetActorRotation(Direction.Rotation());
	}

	if (InspectionStartedAt < 0.0f)
	{
		InspectionStartedAt = Now;
	}

	if (Now - InspectionStartedAt < InspectDuration)
	{
		return;
	}

	const bool bBenchCapture =
		!BenchHidingSpotTag.IsNone()
		&& Spot->ActorHasTag(BenchHidingSpotTag);

	// Inspect without invoking the legacy normal-catch side effect.
	AExpHorrorCharacter* RevealedPlayer = Spot->GetOccupantForCapture();

	if (!IsValid(RevealedPlayer))
	{
		ChangeState(EMainMonsterState::Search);
		return;
	}

	PlayerTarget = RevealedPlayer;
	CapturePlayer(RevealedPlayer, bBenchCapture);
}

// TICK

void AMainMonster::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Footsteps and voicelines run before the AI early-outs below.
	UpdateMonsterAudio(DeltaTime);
	UpdateTension(DeltaTime);

	if (State == EMainMonsterState::Disabled || bPlayerCaught)
	{
		return;
	}

	UWorld* World = GetWorld();
	AAIController* AI = GetMonsterController();

	if (!World || !AI)
	{
		return;
	}

	if (!PlayerTarget.IsValid())
	{
		PlayerTarget = UGameplayStatics::GetPlayerPawn(this, 0);
	}

	if (PlayerTarget.IsValid())
	{
		UDreadboundCaptureCoordinator* GameOver =
			PlayerTarget->FindComponentByClass<
			UDreadboundCaptureCoordinator
			>();

		if (GameOver && GameOver->IsGameOver())
		{
			return;
		}
	}

	const float Now = World->GetTimeSeconds();

	if (State == EMainMonsterState::Attack)
	{
		UpdateHuntPressure(DeltaTime, false);
		UpdateAttack(Now);
		return;
	}

	const bool bSeen = CanSeePlayer();
	UpdateHuntPressure(DeltaTime, bSeen);
	const bool bNoticed = UpdateAwareness(bSeen, DeltaTime);

	if (bSeen && PlayerTarget.IsValid())
	{
		LastSeenLocation = PlayerTarget->GetActorLocation();
		LastSeenVelocity = PlayerTarget->GetVelocity();
		LastSeenAt = Now;
	}

	if (bSeen && bNoticed && PlayerTarget.IsValid())
	{
		bSuspicious = false;

		ChangeState(EMainMonsterState::Chase);

		if (CanReachPlayerForAttack())
		{
			ChangeState(EMainMonsterState::Attack);
			return;
		}
	}
	else if (bSeen && PlayerTarget.IsValid())
	{
		// Noticing: freeze and turn toward the player while the
		// awareness meter fills. Timers are paused so the pause
		// does not eat patrol / search time.
		if (!bSuspicious)
		{
			bSuspicious = true;
			AI->StopMovement();
		}

		FVector ToPlayer =
			PlayerTarget->GetActorLocation() - GetActorLocation();

		ToPlayer.Z = 0.0f;

		if (!ToPlayer.IsNearlyZero())
		{
			SetActorRotation(
				FMath::RInterpTo(
					GetActorRotation(),
					ToPlayer.Rotation(),
					DeltaTime,
					8.0f
				)
			);
		}

		StateStartedAt += DeltaTime;
		NextProgressCheckAt = 0.0f;

		if (State == EMainMonsterState::Patrol && bWaitingAtPatrol)
		{
			WaitUntil += DeltaTime;
		}

		if (State == EMainMonsterState::Search && bSearchingArea)
		{
			SearchEndAt += DeltaTime;
			SearchPointStartedAt += DeltaTime;
			SearchWaitUntil += DeltaTime;
		}

		return;
	}
	else if (bSuspicious)
	{
		// A partly noticed player gets a quiet investigation before the
		// monster returns to its ordinary search pattern.
		bSuspicious = false;
		NextMoveAt = 0.0f;

		if (Awareness >= StalkAwarenessThreshold
			&& State != EMainMonsterState::Stalk)
		{
			ChangeState(EMainMonsterState::Stalk);
		}
	}

	if (PendingDoor.IsValid() && UpdateDoor(Now))
	{
		StateStartedAt += DeltaTime;

		if (State == EMainMonsterState::Search && bSearchingArea)
		{
			SearchEndAt += DeltaTime;
			SearchPointStartedAt += DeltaTime;
			SearchWaitUntil += DeltaTime;
		}
		return;
	}

	// Let the false-departure deadline handle blocked paths rather than
	// teleporting the monster during this audible walk away and back.
	if (FalseDeparturePhase == EFalseDeparturePhase::None)
	{
		UpdateStuckRecovery(Now);
	}

	// Recovery can change state or disable the monster.
	if (State == EMainMonsterState::Disabled)
	{
		return;
	}

	switch (State)
	{
	case EMainMonsterState::Patrol:
		UpdatePatrol(Now);
		break;

	case EMainMonsterState::Chase:
		UpdateChase(Now, bSeen);
		break;

	case EMainMonsterState::Search:
		UpdateSearch(Now, DeltaTime);
		break;

	case EMainMonsterState::InspectHidingSpot:
		UpdateHidingInspection(Now);
		break;

	case EMainMonsterState::Stalk:
		UpdateStalk(Now, DeltaTime);
		break;

	default:
		break;
	}

	if (State != EMainMonsterState::Disabled
		&& State != EMainMonsterState::Attack)
	{
		UpdateDoor(Now);
	}
}

// MOVEMENT AND PATROL

void AMainMonster::MoveTowards(
	const FVector& Destination,
	float Now
)
{
	AAIController* AI = GetMonsterController();

	if (!AI
		|| Destination.ContainsNaN()
		|| PendingDoor.IsValid()
		|| Now < NextMoveAt)
	{
		return;
	}

	const bool bFastUpdate =
		State == EMainMonsterState::Chase
		|| State == EMainMonsterState::InspectHidingSpot;

	const bool bExistingMoveStillMatches =
		bHasMoveGoal
		&& AI->GetMoveStatus() == EPathFollowingStatus::Moving
		&& FVector::DistSquared(Destination, LastMoveGoal) <= FMath::Square(75.0f);

	if (bExistingMoveStillMatches)
	{
		NextMoveAt = Now + (bFastUpdate ? 0.3f : 0.8f);
		return;
	}

	LastMoveGoal = Destination;

	const EPathFollowingRequestResult::Type Result =
		AI->MoveToLocation(
			Destination,
			35.0f,
			false,   // bStopOnOverlap
			true,    // bUsePathfinding
			true,    // bProjectDestinationToNavigation
			false,   // bCanStrafe
			nullptr,
			true     // bAllowPartialPath
		);

	if (Result == EPathFollowingRequestResult::Failed)
	{
		bHasMoveGoal = false;

		// Unreachable / off-navmesh goal: retry a few times, then
		// give the goal up instead of standing still forever.
		NextMoveAt = Now + 0.5f;

		if (++MoveFailCount >= 4)
		{
			GiveUpCurrentGoal(Now);
		}
		return;
	}

	bHasMoveGoal = true;
	MoveFailCount = 0;

	NextMoveAt = Now + (bFastUpdate ? 0.3f : 0.8f);
}

void AMainMonster::GiveUpCurrentGoal(float Now)
{
	MoveFailCount = 0;
	StuckRetries = 0;
	DoorAttempts = 0;

	NextMoveAt = 0.0f;
	NextProgressCheckAt = 0.0f;

	if (AAIController* AI = GetMonsterController())
	{
		AI->StopMovement();
	}

	switch (State)
	{
	case EMainMonsterState::Patrol:
		bHasWanderDestination = false;
		bWaitingAtPatrol = false;

		AdvancePatrol();

		StateStartedAt = Now;
		break;

	case EMainMonsterState::Chase:
	case EMainMonsterState::InspectHidingSpot:
	case EMainMonsterState::Stalk:
		ChangeState(EMainMonsterState::Search);
		break;

	case EMainMonsterState::Search:
		if (FalseDeparturePhase != EFalseDeparturePhase::None)
		{
			FinishFalseDeparture(Now, false);
			break;
		}
		bHasSearchLead = false;

		if (!bSearchingArea)
		{
			// Could not get to the last known position: search
			// right here instead.
			bSearchingArea = true;
			bSearchWaiting = true;

			SearchEndAt = Now + SearchDuration;
			SearchWaitUntil = Now + 1.0f;
		}
		else
		{
			ChooseSearchPoint(Now);
		}
		break;

	default:
		break;
	}
}

void AMainMonster::AdvancePatrol()
{
	const int32 Count = PatrolPoints.Num();

	if (Count <= 0)
	{
		return;
	}

	if (bRandomizePatrol && Count > 1)
	{
		int32 Next = PatrolIndex;

		for (int32 Attempt = 0; Attempt < 8 && Next == PatrolIndex; ++Attempt)
		{
			Next = FMath::RandRange(0, Count - 1);
		}

		PatrolIndex = Next;
	}
	else
	{
		PatrolIndex = (PatrolIndex + 1) % Count;
	}

	bWaitingAtPatrol = false;
	NextMoveAt = 0.0f;

	if (UWorld* World = GetWorld())
	{
		StateStartedAt = World->GetTimeSeconds();
	}
}

void AMainMonster::UpdateWander(float Now)
{
	AAIController* AI = GetMonsterController();

	if (!AI)
	{
		return;
	}

	// No usable patrol points: roam around the spawn location so the
	// monster never just stands in place.
	if (bWaitingAtPatrol)
	{
		if (Now >= WaitUntil)
		{
			bWaitingAtPatrol = false;
			bHasWanderDestination = false;
		}
		return;
	}

	if (!bHasWanderDestination)
	{
		FVector Point;

		if (PickRandomNavPoint(
			DayStartTransform.GetLocation(),
			PatrolWanderRadius,
			Point
		)
			&& FVector::Dist2D(Point, GetActorLocation()) >= 200.0f)
		{
			WanderDestination = Point;
			bHasWanderDestination = true;

			StateStartedAt = Now;
			NextMoveAt = 0.0f;
		}
		else
		{
			bWaitingAtPatrol = true;
			WaitUntil = Now + PatrolWaitTime;
		}
		return;
	}

	const bool bArrived = FVector::Dist2D(
		GetActorLocation(),
		WanderDestination
	) <= 90.0f;

	if (bArrived || Now - StateStartedAt >= PatrolTravelTimeout)
	{
		AI->StopMovement();

		bWaitingAtPatrol = true;
		WaitUntil = Now + PatrolWaitTime;
		return;
	}

	MoveTowards(WanderDestination, Now);
}

void AMainMonster::UpdatePatrol(float Now)
{
	AAIController* AI = GetMonsterController();

	if (!AI)
	{
		return;
	}

	bool bAnyValidPoint = false;

	for (const AActor* Candidate : PatrolPoints)
	{
		if (IsValid(Candidate))
		{
			bAnyValidPoint = true;
			break;
		}
	}

	if (!bAnyValidPoint)
	{
		UpdateWander(Now);
		return;
	}

	PatrolIndex %= PatrolPoints.Num();

	AActor* Point = PatrolPoints[PatrolIndex];

	if (!IsValid(Point))
	{
		AdvancePatrol();
		return;
	}

	if (bWaitingAtPatrol)
	{
		if (Now >= WaitUntil)
		{
			AdvancePatrol();
		}
		return;
	}

	const bool bArrived = FVector::Dist2D(
		GetActorLocation(),
		Point->GetActorLocation()
	) <= 90.0f;

	if (bArrived || Now - StateStartedAt >= PatrolTravelTimeout)
	{
		AI->StopMovement();

		bWaitingAtPatrol = true;
		WaitUntil = Now + PatrolWaitTime;
		return;
	}

	MoveTowards(Point->GetActorLocation(), Now);
}

void AMainMonster::UpdateChase(float Now, bool bVisible)
{
	if (!bVisible && Now - LastSeenAt >= LoseSightDelay)
	{
		ChangeState(EMainMonsterState::Search);
		return;
	}

	MoveTowards(LastSeenLocation, Now);
}

void AMainMonster::UpdateStalk(float Now, float DeltaTime)
{
	AAIController* AI = GetMonsterController();
	if (!AI)
	{
		return;
	}

	const float SafeStalkDuration = FMath::IsFinite(StalkDuration)
		? FMath::Max(StalkDuration, 0.1f)
		: 6.0f;
	if (Now - StateStartedAt >= SafeStalkDuration)
	{
		ChangeState(EMainMonsterState::Search);
		return;
	}

	const bool bArrived = FVector::Dist2D(
		GetActorLocation(),
		LastSeenLocation
	) <= 125.0f;

	if (bArrived)
	{
		AI->StopMovement();
		bHasMoveGoal = false;
		AddActorWorldRotation(FRotator(0.0f, 35.0f * DeltaTime, 0.0f));
		return;
	}

	MoveTowards(LastSeenLocation, Now);
}

// SEARCH

void AMainMonster::UpdateHuntPressure(float DeltaTime, bool bSeen)
{
	if (!bUseHuntPacing)
	{
		HuntPressure = 0.0f;
		return;
	}

	const float Step = FMath::Clamp(DeltaTime, 0.0f, 0.25f);
	const float Gain = FMath::Clamp(HuntPressureGain, 0.01f, 1.0f);
	const float Decay = FMath::Clamp(HuntPressureDecay, 0.01f, 1.0f);

	if (bSeen || State == EMainMonsterState::Chase || State == EMainMonsterState::Attack)
	{
		HuntPressure += Gain * Step;
	}
	else if (State == EMainMonsterState::Search || State == EMainMonsterState::Stalk
		|| State == EMainMonsterState::InspectHidingSpot)
	{
		HuntPressure += Gain * 0.45f * Step;
	}
	else
	{
		HuntPressure -= Decay * Step;
	}

	HuntPressure = FMath::Clamp(HuntPressure, 0.0f, 1.0f);
}

void AMainMonster::EndAreaSearch(float Now)
{
	const bool bGiveRelief = bUseHuntPacing && HuntReliefDuration > 0.0f
		&& HuntPressure >= FMath::Clamp(HuntReliefThreshold, 0.0f, 1.0f);

	ChangeState(EMainMonsterState::Patrol);
	if (!bGiveRelief)
	{
		return;
	}

	HuntReliefUntil = Now + FMath::Clamp(HuntReliefDuration, 0.0f, 30.0f);

	// Choose a nearby patrol point outside the last evidence area. Do not use
	// the player's true location. The usual movement code still owns pathing.
	const FVector Origin = GetActorLocation();
	double BestTravelSq = TNumericLimits<double>::Max();
	int32 BestIndex = INDEX_NONE;
	for (int32 Index = 0; Index < PatrolPoints.Num(); ++Index)
	{
		const AActor* Point = PatrolPoints[Index];
		if (!IsValid(Point))
		{
			continue;
		}
		const FVector To = Point->GetActorLocation();
		const double TravelSq = FVector::DistSquared2D(Origin, To);
		if (TravelSq >= FMath::Square(200.0)
			&& FVector::DistSquared2D(LastSeenLocation, To) >= FMath::Square(650.0)
			&& TravelSq < BestTravelSq)
		{
			BestTravelSq = TravelSq;
			BestIndex = Index;
		}
	}
	if (BestIndex != INDEX_NONE)
	{
		PatrolIndex = BestIndex;
	}
	else
	{
		AdvancePatrol();
	}

	UE_LOG(LogTemp, Verbose, TEXT("Hunt pacing: %s returning to patrol after a sustained search."), *GetName());
}

bool AMainMonster::TryStartFalseDeparture(float Now)
{
	if (!bUseFalseDeparture || bTriedFalseDeparture
		|| State != EMainMonsterState::Search || !bSearchingArea
		|| SearchEndAt - Now < 1.5f)
	{
		return false;
	}

	bTriedFalseDeparture = true;
	const float Chance = FMath::Clamp(FalseDepartureChance, 0.0f, 1.0f);
	if (Chance <= 0.0f || FMath::FRand() >= Chance)
	{
		return false;
	}

	const FVector Origin = GetActorLocation();
	const float Radius = FMath::Clamp(FalseDepartureRadius, 250.0f, 1600.0f);
	const double MinTravelSq = FMath::Square(static_cast<double>(Radius) * 0.48);
	const double CurrentClueDistance = FVector::Dist2D(Origin, LastSeenLocation);
	FVector ReturnPoint;
	if (!ProjectToNavigation(Origin, ReturnPoint, FVector(120.0, 120.0, 250.0)))
	{
		return false;
	}

	// No player position or hiding occupancy is read here. Just walk farther
	// from the clue on reachable navigation, or skip the beat in a small room.
	for (int32 Attempt = 0; Attempt < 6; ++Attempt)
	{
		FVector Candidate;
		if (!PickRandomNavPoint(Origin, Radius, Candidate)
			|| FVector::DistSquared2D(Candidate, Origin) < MinTravelSq
			|| FVector::Dist2D(Candidate, LastSeenLocation) < CurrentClueDistance + 150.0)
		{
			continue;
		}

		FalseDepartureOrigin = ReturnPoint;
		FalseDepartureDestination = Candidate;
		FalseDepartureDeadline = Now + 4.5f;
		FalseDeparturePhase = EFalseDeparturePhase::Leaving;
		SearchHidingSpot.Reset();
		SetWalking();
		NextMoveAt = 0.0f;
		bHasMoveGoal = false;
		MoveTowards(FalseDepartureDestination, Now);
		UE_LOG(LogTemp, Verbose, TEXT("False departure started: %s"), *GetName());
		return true;
	}

	return false;
}

bool AMainMonster::UpdateFalseDeparture(float Now)
{
	if (FalseDeparturePhase == EFalseDeparturePhase::None)
	{
		return false;
	}

	AAIController* AI = GetMonsterController();
	if (!bUseFalseDeparture || !AI)
	{
		FinishFalseDeparture(Now, false);
		return true;
	}

	if (FalseDeparturePhase == EFalseDeparturePhase::Listening)
	{
		if (Now >= FalseDepartureDeadline)
		{
			FalseDeparturePhase = EFalseDeparturePhase::Returning;
			FalseDepartureDeadline = Now + 4.5f;
			bHasMoveGoal = false;
			NextMoveAt = 0.0f;
			MoveTowards(FalseDepartureOrigin, Now);
			UE_LOG(LogTemp, Verbose, TEXT("False departure return: %s"), *GetName());
		}
		return true;
	}

	const bool bLeaving = FalseDeparturePhase == EFalseDeparturePhase::Leaving;
	const FVector Destination = bLeaving ? FalseDepartureDestination : FalseDepartureOrigin;
	const bool bArrived = FVector::DistSquared2D(GetActorLocation(), Destination)
		<= FMath::Square(90.0);
	if (bArrived)
	{
		AI->StopMovement();
		bHasMoveGoal = false;
		if (bLeaving)
		{
			FalseDeparturePhase = EFalseDeparturePhase::Listening;
			FalseDepartureDeadline = Now + FMath::Clamp(FalseDeparturePauseSeconds, 0.5f, 8.0f);
			// This is an intentional stop, not a blocked move.
			NextProgressCheckAt = 0.0f;
		}
		else
		{
			FinishFalseDeparture(Now, true);
		}
		return true;
	}

	if (Now >= FalseDepartureDeadline)
	{
		FinishFalseDeparture(Now, false);
		return true;
	}

	MoveTowards(Destination, Now);
	return true;
}

void AMainMonster::FinishFalseDeparture(float Now, bool bReturned)
{
	FalseDeparturePhase = EFalseDeparturePhase::None;
	if (AAIController* AI = GetMonsterController())
	{
		AI->StopMovement();
	}
	bHasMoveGoal = false;
	NextMoveAt = 0.0f;
	NextProgressCheckAt = 0.0f;

	if (bReturned)
	{
		SearchEndAt = FMath::Max(SearchEndAt, Now + 4.5f);
		if (ChooseReturnInspection(Now))
		{
			return;
		}
	}
	bSearchWaiting = true;
	SearchWaitUntil = Now + 0.8f;
}

bool AMainMonster::ChooseReturnInspection(float Now)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	// Rank nearby furniture using the clue and walk distance, NOT whether
	// it is occupied. The existing inspection path checks only on arrival.
	const FVector Origin = GetActorLocation();
	struct FInspectionCandidate
	{
		AHorrorHidingSpot* Spot;
		double Score;
	};
	TArray<FInspectionCandidate> Nearby;

	for (TActorIterator<AHorrorHidingSpot> It(World); It; ++It)
	{
		AHorrorHidingSpot* Spot = *It;
		if (!IsValid(Spot))
		{
			continue;
		}
		const FVector Point = Spot->GetInspectLocation();
		const double ClueSq = FVector::DistSquared2D(Point, LastSeenLocation);
		const double TravelSq = FVector::DistSquared2D(Point, Origin);
		if (ClueSq > FMath::Square(425.0) || TravelSq > FMath::Square(600.0))
		{
			continue;
		}
		const FInspectionCandidate Entry{ Spot, ClueSq + 0.4 * TravelSq };
		Nearby.Add(Entry);
	}

	Nearby.Sort([](const FInspectionCandidate& A, const FInspectionCandidate& B)
		{
			return A.Score < B.Score;
		});

	const int32 Count = FMath::Min(Nearby.Num(), 3);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		AHorrorHidingSpot* Spot = Nearby[Index].Spot;
		FVector NavPoint;
		if (ProjectToNavigation(Spot->GetInspectLocation(), NavPoint, FVector(100.0, 100.0, 180.0)))
		{
			SearchHidingSpot = Spot;
			SearchDestination = NavPoint;
			SearchPointStartedAt = Now;
			bSearchWaiting = false;
			VisitedSearchPoints.Add(NavPoint);
			return true;
		}
	}
	return false;
}

void AMainMonster::ChooseSearchPoint(float Now)
{
	SearchPointStartedAt = Now;
	NextMoveAt = 0.0f;
	bSearchWaiting = false;
	SearchHidingSpot.Reset();

	// Remember where we have already looked so the monster sweeps
	// the area instead of re-checking the same corner.
	VisitedSearchPoints.Add(GetActorLocation());

	while (VisitedSearchPoints.Num() > 12)
	{
		VisitedSearchPoints.RemoveAt(0);
	}

	const float BaseRememberedSpotChance = FMath::IsFinite(RememberedSpotSearchChance)
		? FMath::Clamp(RememberedSpotSearchChance, 0.0f, 1.0f)
		: 0.35f;

	const float RememberedChance = BaseRememberedSpotChance
		* (LastSeenVelocity.SizeSquared2D() > FMath::Square(50.0) ? 1.0f : 0.8f);
	if (RememberedHidingSpotNames.Num() > 0 && FMath::FRand() < RememberedChance)
	{
		TArray<AHorrorHidingSpot*> Candidates;
		const float CandidateRadius = FMath::Max(SearchRadius * 1.5f, 150.0f);

		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<AHorrorHidingSpot> It(World); It; ++It)
			{
				AHorrorHidingSpot* Spot = *It;
				if (!IsValid(Spot)
					|| !RememberedHidingSpotNames.Contains(Spot->GetFName())
					|| FVector::Dist2D(
						Spot->GetInspectLocation(),
						LastSeenLocation
					) > CandidateRadius)
				{
					continue;
				}

				bool bWasVisited = false;
				for (const FVector& Visited : VisitedSearchPoints)
				{
					if (FVector::Dist2D(Spot->GetInspectLocation(), Visited) < 150.0f)
					{
						bWasVisited = true;
						break;
					}
				}

				if (!bWasVisited)
				{
					Candidates.Add(Spot);
				}
			}
		}

		if (Candidates.Num() > 0)
		{
			AHorrorHidingSpot* Spot =
				Candidates[FMath::RandRange(0, Candidates.Num() - 1)];
			FVector NavLocation;

			if (ProjectToNavigation(
				Spot->GetInspectLocation(),
				NavLocation,
				FVector(100.0f, 100.0f, 200.0f)
			))
			{
				SearchHidingSpot = Spot;
				SearchDestination = NavLocation;
				VisitedSearchPoints.Add(NavLocation);
				return;
			}
		}
	}

	const float SafeNoiseStrength = FMath::IsFinite(LastNoiseStrength)
		? FMath::Clamp(LastNoiseStrength, 0.0f, 1.0f)
		: 0.5f;
	const float EffectiveSearchRadius = SearchRadius
		* FMath::Lerp(0.5f, 1.5f, SafeNoiseStrength);

	// Rank a small batch instead of taking the first acceptable random point.
	// Near the last clue wins, with a slight bias along the observed heading.
	const FVector Heading = LastSeenVelocity.GetSafeNormal2D();
	const FVector Origin = GetActorLocation();
	FVector BestPoint = FVector::ZeroVector;
	double BestScore = -TNumericLimits<double>::Max();
	bool bFound = false;

	for (int32 Attempt = 0; Attempt < 5; ++Attempt)
	{
		FVector Point;
		if (!PickRandomNavPoint(LastSeenLocation, EffectiveSearchRadius, Point)
			|| FVector::DistSquared2D(Point, Origin) < FMath::Square(100.0))
		{
			continue;
		}

		bool bFresh = true;
		for (const FVector& Visited : VisitedSearchPoints)
		{
			if (FVector::DistSquared2D(Point, Visited) < FMath::Square(150.0))
			{
				bFresh = false;
				break;
			}
		}

		const double Radius = FMath::Max(static_cast<double>(EffectiveSearchRadius), 1.0);
		const double EvidenceDistance = FVector::Dist2D(Point, LastSeenLocation) / Radius;
		const double HeadingBias = FVector::DotProduct(
			(Point - LastSeenLocation).GetSafeNormal2D(), Heading);
		const double Score = (bFresh ? 1.5 : 0.0) - EvidenceDistance
			+ HeadingBias * 0.25 + FMath::FRand() * 0.12;

		if (!bFound || Score > BestScore)
		{
			bFound = true;
			BestScore = Score;
			BestPoint = Point;
		}
	}

	if (bFound)
	{
		SearchDestination = BestPoint;
		VisitedSearchPoints.Add(BestPoint);
		return;
	}

	bSearchWaiting = true;
	SearchWaitUntil = Now + 1.5f;
}

void AMainMonster::UpdateSearch(float Now, float DeltaTime)
{
	AAIController* AI = GetMonsterController();

	if (!AI)
	{
		return;
	}

	if (!bSearchingArea)
	{
		const bool bArrived = FVector::Dist2D(
			GetActorLocation(),
			LastSeenLocation
		) <= 90.0f;

		if (bArrived || Now - StateStartedAt >= SearchTravelTimeout)
		{
			AI->StopMovement();

			// Continue along the player's heading before settling
			// into the area search.
			if (bHasSearchLead)
			{
				bHasSearchLead = false;

				LastSeenLocation = SearchLeadPoint;
				SearchDestination = SearchLeadPoint;

				StateStartedAt = Now;
				NextMoveAt = 0.0f;
				return;
			}

			bSearchingArea = true;
			bSearchWaiting = true;

			const float SafeNoiseStrength = FMath::IsFinite(LastNoiseStrength)
				? FMath::Clamp(LastNoiseStrength, 0.0f, 1.0f)
				: 0.5f;
			SearchEndAt = Now + SearchDuration
				* FMath::Lerp(0.5f, 1.5f, SafeNoiseStrength);
			SearchWaitUntil = Now + 1.5f;
		}
		else
		{
			MoveTowards(LastSeenLocation, Now);
		}
		return;
	}

	if (UpdateFalseDeparture(Now))
	{
		return;
	}

	if (Now >= SearchEndAt)
	{
		EndAreaSearch(Now);
		return;
	}

	if (bSearchWaiting)
	{
		AddActorWorldRotation(
			FRotator(0.0f, 90.0f * DeltaTime, 0.0f)
		);

		if (Now >= SearchWaitUntil && !TryStartFalseDeparture(Now))
		{
			ChooseSearchPoint(Now);
		}
		return;
	}

	const bool bArrived = FVector::Dist2D(
		GetActorLocation(),
		SearchDestination
	) <= 90.0f;

	if (bArrived || Now - SearchPointStartedAt >= 4.0f)
	{
		AI->StopMovement();
		bHasMoveGoal = false;

		if (AHorrorHidingSpot* Spot = SearchHidingSpot.Get())
		{
			SearchHidingSpot.Reset();

			if (bArrived && IsValid(Spot)
				&& !Spot->IsAvailable()
				&& IsPlayerHidden())
			{
				WitnessedSpot = Spot;
				ChangeState(EMainMonsterState::InspectHidingSpot);
				return;
			}
		}

		bSearchWaiting = true;
		SearchWaitUntil = Now + 1.5f;
		return;
	}

	MoveTowards(SearchDestination, Now);
}

// DOORS

void AMainMonster::ClearDoor()
{
	// Interrupted crossings leave the door open.
	PendingDoor.Reset();

	bDoorRequested = false;
	bDoorPassing = false;

	NextMoveAt = 0.0f;
	NextProgressCheckAt = 0.0f;
	bHasMoveGoal = false;
}

bool AMainMonster::UpdateDoor(float Now)
{
	AAIController* AI = GetMonsterController();

	if (!AI || !GetWorld())
	{
		return false;
	}

	if (PendingDoor.IsValid())
	{
		AHorrorLockedDoor* Door = PendingDoor.Get();

		if (!IsValid(Door) || Door->IsLocked())
		{
			ClearDoor();
			DoorRetryAt = Now + 2.0f;
			return false;
		}

		if (bDoorPassing)
		{
			if (!Door->IsFullyOpen())
			{
				bDoorPassing = false;
				bDoorRequested = false;
				DoorStartedAt = Now;

				AI->StopMovement();
				return true;
			}

			const float Passed = FVector::DotProduct(
				GetActorLocation() - DoorCrossingPoint,
				DoorDirection
			);

			const bool bArrived = FVector::Dist2D(
				GetActorLocation(),
				DoorExit
			) <= 45.0f;

			const float MinimumClearance =
				GetCapsuleComponent()->GetScaledCapsuleRadius()
				+ 20.0f;

			if (bArrived && Passed > MinimumClearance)
			{
				// A hunting monster does not waste time closing doors.
				if (State != EMainMonsterState::Chase
					&& State != EMainMonsterState::InspectHidingSpot)
				{
					Door->RequestCloseForAI();
				}

				DoorAttempts = 0;

				ClearDoor();
				return false;
			}

			if (Now - DoorPassStartedAt
				>= FMath::Max(DoorPassTimeout, 1.0f))
			{
				UE_LOG(
					LogTemp,
					Warning,
					TEXT("MainMonster: Door traversal timed out: %s"),
					*Door->GetName()
				);

				ClearDoor();
				DoorRetryAt = Now + 1.0f;

				GiveUpCurrentGoal(Now);

				StateStartedAt = Now;
				return false;
			}

			const bool bDoorMoveAlreadyMatches =
				bHasMoveGoal
				&& AI->GetMoveStatus() == EPathFollowingStatus::Moving
				&& FVector::DistSquared(DoorExit, LastMoveGoal) <= FMath::Square(25.0f);

			if (Now >= NextMoveAt && !bDoorMoveAlreadyMatches)
			{
				LastMoveGoal = DoorExit;
				const EPathFollowingRequestResult::Type DoorMoveResult =
					AI->MoveToLocation(DoorExit, 25.0f, false);
				bHasMoveGoal =
					DoorMoveResult != EPathFollowingRequestResult::Failed;
				NextMoveAt = Now + 0.8f;
			}
			return true;
		}

		AI->StopMovement();

		if (UCharacterMovementComponent* Movement = GetCharacterMovement())
		{
			Movement->StopMovementImmediately();
		}

		if (Now - DoorStartedAt
			>= FMath::Max(DoorWaitTimeout, 1.0f))
		{
			ClearDoor();
			DoorRetryAt = Now + 2.0f;

			// Door keeps refusing to open: stop trying this route.
			if (++DoorAttempts >= 3)
			{
				GiveUpCurrentGoal(Now);
			}
			return false;
		}

		if (!bDoorRequested
			&& Now - DoorStartedAt >= DoorReactionDelay)
		{
			bDoorRequested = Door->RequestOpenForAI();

			if (!bDoorRequested)
			{
				ClearDoor();
				DoorRetryAt = Now + 2.0f;

				if (++DoorAttempts >= 3)
				{
					GiveUpCurrentGoal(Now);
				}
				return false;
			}
		}

		if (bDoorRequested && Door->IsFullyOpen())
		{
			bDoorPassing = true;
			DoorPassStartedAt = Now;
			NextMoveAt = 0.0f;
		}
		return true;
	}

	if (Now < DoorRetryAt
		|| AI->GetMoveStatus() != EPathFollowingStatus::Moving)
	{
		return false;
	}

	const FVector Start = GetActorLocation();

	FVector Direction =
		AI->GetImmediateMoveDestination() - Start;

	Direction.Z = 0.0f;

	const float SegmentDistance = Direction.Size();

	if (!Direction.Normalize())
	{
		return false;
	}

	const FVector End =
		Start + Direction
		* FMath::Min(DoorCheckDistance, SegmentDistance);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	const float Radius = FMath::Clamp(
		GetCapsuleComponent()->GetScaledCapsuleRadius() * 0.75f,
		10.0f,
		35.0f
	);

	FHitResult Hit;

	if (!GetWorld()->SweepSingleByChannel(
		Hit,
		Start,
		End,
		FQuat::Identity,
		ECC_Visibility,
		FCollisionShape::MakeSphere(Radius),
		Params
	))
	{
		return false;
	}

	AHorrorLockedDoor* Door =
		Cast<AHorrorLockedDoor>(Hit.GetActor());

	if (!IsValid(Door) || Door->IsLocked() || Door->IsFullyOpen())
	{
		return false;
	}

	FVector CrossingPoint = Hit.ImpactPoint;

	CrossingPoint.Z =
		Start.Z
		- GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	const FVector DesiredExit =
		CrossingPoint + Direction
		* FMath::Max(DoorPassThroughDistance, 100.0f);

	FVector ProjectedExit;

	if (!ProjectToNavigation(
		DesiredExit,
		ProjectedExit,
		FVector(60.0f, 60.0f, 150.0f)
	))
	{
		return false;
	}

	const float ExitDistance = FVector::DotProduct(
		ProjectedExit - CrossingPoint,
		Direction
	);

	if (ExitDistance
		<= GetCapsuleComponent()->GetScaledCapsuleRadius()
		+ 45.0f)
	{
		return false;
	}

	PendingDoor = Door;

	DoorDirection = Direction;
	DoorCrossingPoint = CrossingPoint;
	DoorExit = ProjectedExit;

	DoorStartedAt = Now;
	bDoorRequested = false;
	bDoorPassing = false;

	AI->StopMovement();

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
	}

	return true;
}

// BLOCKED MOVEMENT RECOVERY

bool AMainMonster::TryUnstuckTeleport()
{
	if (!bAllowUnstuckTeleport || !GetWorld())
	{
		return false;
	}

	// Never pop the monster in or out of existence in front of the player.
	if (WasRecentlyRendered(1.0f))
	{
		return false;
	}

	if (PlayerTarget.IsValid()
		&& FVector::DistSquared(
			GetActorLocation(),
			PlayerTarget->GetActorLocation()
		) < FMath::Square(600.0f))
	{
		return false;
	}

	FVector Candidate = GetActorLocation();

	const FVector ToGoal =
		(LastMoveGoal - Candidate).GetSafeNormal2D();

	// Nudge a little toward where the monster was heading.
	if (!ToGoal.IsNearlyZero())
	{
		Candidate += ToGoal * 200.0f;
	}

	FVector Projected;

	if (!ProjectToNavigation(
		Candidate,
		Projected,
		FVector(150.0f, 150.0f, 300.0f)
	)
		&& !ProjectToNavigation(
			GetActorLocation(),
			Projected,
			FVector(300.0f, 300.0f, 500.0f)
		))
	{
		return false;
	}

	Projected.Z +=
		GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 5.0f;

	const bool bMoved = TeleportTo(
		Projected,
		GetActorRotation(),
		false,
		false
	);

	if (bMoved)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("MainMonster: Unstuck teleport used.")
		);

		ProgressLocation = GetActorLocation();
	}

	return bMoved;
}

void AMainMonster::UpdateStuckRecovery(float Now)
{
	AAIController* AI = GetMonsterController();

	const bool bIntentionallyWaiting =
		(State == EMainMonsterState::Patrol && bWaitingAtPatrol)
		|| (State == EMainMonsterState::Search && bSearchWaiting)
		|| State == EMainMonsterState::Attack;

	if (!AI || PendingDoor.IsValid() || bIntentionallyWaiting)
	{
		NextProgressCheckAt = 0.0f;
		return;
	}

	if (NextProgressCheckAt <= 0.0f)
	{
		ProgressLocation = GetActorLocation();

		NextProgressCheckAt =
			Now + FMath::Max(StuckCheckTime, 1.0f);
		return;
	}

	if (Now < NextProgressCheckAt)
	{
		return;
	}

	const bool bStuck =
		AI->GetMoveStatus() == EPathFollowingStatus::Moving
		&& FVector::Dist2D(
			ProgressLocation,
			GetActorLocation()
		) < 10.0f;

	ProgressLocation = GetActorLocation();

	NextProgressCheckAt =
		Now + FMath::Max(StuckCheckTime, 1.0f);

	if (!bStuck)
	{
		StuckRetries = 0;

		// Long quiet spell: forget earlier stuck events.
		if (Now - LastStuckSkipAt > 30.0f)
		{
			StuckSkips = 0;
		}
		return;
	}

	AI->StopMovement();
	NextMoveAt = 0.0f;

	// First two detections only repath.
	if (++StuckRetries < 3)
	{
		return;
	}

	StuckRetries = 0;
	LastStuckSkipAt = Now;

	// Stuck again shortly after a skip: try a hidden teleport first.
	if (StuckSkips >= 1 && TryUnstuckTeleport())
	{
		StuckSkips = 0;
		return;
	}

	++StuckSkips;
	GiveUpCurrentGoal(Now);
}

// ATTACK AND CAPTURE

void AMainMonster::UpdateAttack(float Now)
{
	// Keep facing the player during the windup.
	if (PlayerTarget.IsValid())
	{
		FVector ToPlayer =
			PlayerTarget->GetActorLocation() - GetActorLocation();

		ToPlayer.Z = 0.0f;

		if (!ToPlayer.IsNearlyZero())
		{
			SetActorRotation(ToPlayer.Rotation());
		}
	}

	const float SafeAttackWindup = FMath::IsFinite(AttackWindup)
		? FMath::Clamp(AttackWindup, 0.0f, 3600.0f)
		: 0.6f;

	if (Now - StateStartedAt < SafeAttackWindup)
	{
		return;
	}

	// The player gets some leeway to drift during the windup so the
	// attack does not whiff on a single step backwards.
	if (!CanReachPlayerForAttack(AttackRangeLeeway))
	{
		if (CanSeePlayer())
		{
			ChangeState(EMainMonsterState::Chase);
		}
		else
		{
			ChangeState(EMainMonsterState::Search);
		}
		return;
	}

	CapturePlayer(PlayerTarget.Get());
}

void AMainMonster::CapturePlayer(APawn* Player, bool bBenchCapture)
{
	if (!IsValid(Player))
	{
		ChangeState(EMainMonsterState::Search);
		return;
	}

	UDreadboundCaptureCoordinator* GameOver =
		Player->FindComponentByClass<UDreadboundCaptureCoordinator>();

	if (!GameOver)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("MainMonster: Player needs DreadboundCaptureCoordinator.")
		);

		ChangeState(EMainMonsterState::Disabled);
		return;
	}

	if (GameOver->IsGameOver())
	{
		return;
	}

	bPlayerCaught = GameOver->TryStartCapture(this, bBenchCapture
		? EDreadboundCaptureKind::Bench : EDreadboundCaptureKind::Dungeon);
	if (bPlayerCaught) PlayHaptic(DeathHaptic);

	if (!bPlayerCaught)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("MainMonster: capture request was rejected.")
		);

		ChangeState(EMainMonsterState::Search);
	}
}

void AMainMonster::PlayCatchVoiceLine() const
{
	if (!IsValid(CatchVoiceLine.Get())) return;

	const FName HeadBone(TEXT("head"));
	const USkeletalMeshComponent* CaptureMesh = GetMesh();
	const FVector VoiceLocation = CaptureMesh && CaptureMesh->DoesSocketExist(HeadBone)
		? CaptureMesh->GetSocketLocation(HeadBone) : GetActorLocation();
	UGameplayStatics::PlaySoundAtLocation(this, CatchVoiceLine.Get(), VoiceLocation);
}

float AMainMonster::PlayCaptureMontage(EDreadboundCaptureKind Kind, UAnimMontage*& OutMontage)
{
	OutMontage = nullptr;
	auto* CaptureMesh = GetMesh();
	auto* Anim = CaptureMesh ? CaptureMesh->GetAnimInstance() : nullptr;
	if (!Anim) return 0.f;

	UAnimSequence* PreferredSequence = Kind == EDreadboundCaptureKind::Forest ? ForestCatchSequence.Get()
		: DungeonCatchSequence.Get();
	if (!IsValid(PreferredSequence) && Kind == EDreadboundCaptureKind::Bench)
	{
		PreferredSequence = BenchCatchSequence.Get();
	}

	UAnimMontage* PreferredMontage = Kind == EDreadboundCaptureKind::Forest ? ForestCatchMontage.Get()
		: Kind == EDreadboundCaptureKind::Bench ? BenchCatchMontage.Get()
		: DungeonCatchMontage.Get();

	const auto TryMontage = [Anim, &OutMontage](UAnimMontage* Montage)
	{
		if (!IsValid(Montage)) return 0.f;
		const float Duration = Anim->Montage_Play(Montage, 1.f, EMontagePlayReturnType::Duration, 0.f, false);
		if (!FMath::IsFinite(Duration) || Duration <= 0.f) return 0.f;
		OutMontage = Montage;
		return Duration;
	};

	const auto TrySequence = [Anim, &OutMontage](UAnimSequence* Sequence, FName Slot)
	{
		if (!IsValid(Sequence) || Slot.IsNone() || Sequence->GetPlayLength() <= 0.f) return 0.f;
		UAnimMontage* DynamicMontage = Anim->PlaySlotAnimationAsDynamicMontage(Sequence, Slot, .1f, .15f, 1.f, 1);
		if (!IsValid(DynamicMontage)) return 0.f;
		OutMontage = DynamicMontage;
		return DynamicMontage->GetPlayLength();
	};

	if (const float Duration = TrySequence(PreferredSequence, CaptureSequenceSlot); Duration > 0.f) return Duration;
	if (const float Duration = TryMontage(PreferredMontage); Duration > 0.f) return Duration;

	if (Kind == EDreadboundCaptureKind::Bench)
	{
		if (const float Duration = TrySequence(BenchKneelDragAnimation.Get(), BenchFallbackSlot); Duration > 0.f) return Duration;
		if (DungeonCatchSequence.Get() != PreferredSequence)
		{
			if (const float Duration = TrySequence(DungeonCatchSequence.Get(), CaptureSequenceSlot); Duration > 0.f) return Duration;
		}
		if (DungeonCatchMontage.Get() != PreferredMontage) return TryMontage(DungeonCatchMontage.Get());
	}
	return 0.f;
}

// DAY RESET / SAVE RESTORE

void AMainMonster::ResetForNewDay(bool bEnableAfterReset)
{
	UWorld* World = GetWorld();

	if (!World)
	{
		return;
	}

	SetMonsterEnabled(false);

	bPlayerCaught = false;

	ClearDoor();
	WitnessedSpot.Reset();
	SearchHidingSpot.Reset();

	PlayerTarget = UGameplayStatics::GetPlayerPawn(this, 0);

	LastSeenLocation = FVector::ZeroVector;
	LastSeenVelocity = FVector::ZeroVector;
	SearchDestination = FVector::ZeroVector;
	SearchLeadPoint = FVector::ZeroVector;
	WanderDestination = FVector::ZeroVector;
	LastMoveGoal = FVector::ZeroVector;

	VisitedSearchPoints.Reset();

	LastSeenAt = -1000.0f;
	InspectionStartedAt = -1.0f;
	LastStuckSkipAt = -1000.0f;

	Awareness = 0.0f;
	LastNoiseStrength = 0.5f;
	LastNoiseRetargetAt = -1000.0f;
	HuntReliefUntil = -1000.0f;
	HuntPressure = 0.0f;
	FalseDeparturePhase = EFalseDeparturePhase::None;
	FalseDepartureDeadline = 0.0f;
	bTriedFalseDeparture = false;

	PatrolIndex = 0;
	StuckRetries = 0;
	StuckSkips = 0;
	MoveFailCount = 0;
	DoorAttempts = 0;

	bWaitingAtPatrol = false;
	bSearchingArea = false;
	bSearchWaiting = false;
	bSuspicious = false;
	bHasSearchLead = false;
	bHasWanderDestination = false;

	WaitUntil = 0.0f;
	SearchEndAt = 0.0f;
	SearchPointStartedAt = 0.0f;
	SearchWaitUntil = 0.0f;

	DoorStartedAt = 0.0f;
	DoorRetryAt = 0.0f;
	DoorPassStartedAt = 0.0f;

	NextMoveAt = 0.0f;
	NextProgressCheckAt = 0.0f;
	bHasMoveGoal = false;

	StopFootstepAudio();
	FootstepTimer = 0.0f;
	LastVoiceIndex = -1;
	LastSpottedVoiceIndex = -1;
	LastStalkCueIndex = -1;
	LastSpottedVoiceAt = -1000.0f;
	LastStalkCueAt = -1000.0f;
	CurrentTension = 0.0f;
	NextChaseHapticAt = 0.0f;
	StopHeartbeat();
	VoiceTimer = FMath::FRandRange(VoiceMinInterval, VoiceMaxInterval);

	if (IsValid(VoiceComponent) && VoiceComponent->IsPlaying())
	{
		VoiceComponent->Stop();
	}

	SetActorTransform(
		DayStartTransform,
		false,
		nullptr,
		ETeleportType::TeleportPhysics
	);

	ProgressLocation = GetActorLocation();

	if (USkeletalMeshComponent* MonsterMesh = GetMesh())
	{
		if (UAnimInstance* MonsterAnim =
			MonsterMesh->GetAnimInstance())
		{
			MonsterAnim->StopAllMontages(0.0f);
		}

		if (DayStartAnimClass)
		{
			MonsterMesh->SetAnimationMode(
				EAnimationMode::AnimationBlueprint
			);

			MonsterMesh->SetAnimInstanceClass(DayStartAnimClass);
			MonsterMesh->InitAnim(true);
		}
	}

	if (AAIController* MonsterController = GetMonsterController())
	{
		MonsterController->StopMovement();

		MonsterController->ClearFocus(
			EAIFocusPriority::Gameplay
		);

		MonsterController->SetControlRotation(
			DayStartTransform.Rotator()
		);
	}

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->SetComponentTickEnabled(true);
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(MOVE_Walking);
	}

	SetActorTickEnabled(true);

	State = EMainMonsterState::Disabled;
	StateStartedAt = World->GetTimeSeconds();

	ApplySelectedDifficulty();

	if (bEnableAfterReset)
	{
		SetMonsterEnabled(bStartEnabled);
	}
}
