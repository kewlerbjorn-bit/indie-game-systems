#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "HorrorRunSaveGame.h"
#include "MainMonster.generated.h"

class AAIController;
class AActor;
class APawn;
class AHorrorLockedDoor;
class AHorrorHidingSpot;
class AExpHorrorCharacter;
class UMonsterHearingComponent;
class UAnimInstance;
class UAnimSequence;
class UAnimMontage;
enum class EDreadboundCaptureKind : uint8;
class UHorrorSaveSubsystem;
class UAudioComponent;
class USoundBase;
class USoundAttenuation;
class UHapticFeedbackEffect_Base;

UENUM(BlueprintType)
enum class EMainMonsterState : uint8
{
	Patrol,
	Chase,
	Search,
	Attack,
	Disabled,
	InspectHidingSpot,
	Stalk
};

UCLASS()
class EXPHORROR_API AMainMonster : public ACharacter
{
	GENERATED_BODY()

	friend class UHorrorSaveSubsystem;

public:
	AMainMonster();

	float PlayCaptureMontage(EDreadboundCaptureKind Kind, UAnimMontage*& OutMontage);
	void PlayCatchVoiceLine() const;
	FName GetCaptureHandSocket() const { return CaptureHandSocket; }
	const FVector& GetCaptureHandOffset() const { return CaptureHandOffset; }
	UAnimSequence* GetDungeonCatchSequence() const { return DungeonCatchSequence.Get(); }

	virtual void Tick(float DeltaTime) override;

	void SetWalking();
	void SetChasing();

	// NoiseStrength is normalized from 0 to 1. Pass NoiseSource for decoys;
	// the monster ignores its own reported noise.
	UFUNCTION(BlueprintCallable, Category = "Monster|Hearing")
	bool InvestigateNoise(
		const FVector& NoiseLocation,
		float NoiseStrength = 1.0f,
		AActor* NoiseSource = nullptr
	);

	void NotifyPlayerEnteredHiding(
		AHorrorHidingSpot* Spot,
		AExpHorrorCharacter* Player
	);

	void ResetForNewDay(bool bEnableAfterReset = true);

	// Normally called by HorrorSaveSubsystem.
	UFUNCTION(BlueprintCallable, Category = "Monster|Difficulty")
	void ApplyDifficulty(EHorrorDifficulty NewDifficulty);

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Monster|Difficulty")
	EHorrorDifficulty CurrentDifficulty = EHorrorDifficulty::Normal;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Monster|Hearing")
	TObjectPtr<UMonsterHearingComponent> HearingComponent;

	// Hunt pacing changes where the monster patrols, never what it knows.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Hunt Pacing")
	bool bUseHuntPacing = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Hunt Pacing",
		meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float HuntPressureGain = 0.13f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Hunt Pacing",
		meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float HuntPressureDecay = 0.10f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Hunt Pacing",
		meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HuntReliefThreshold = 0.72f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Hunt Pacing",
		meta = (ClampMin = "0.0", ClampMax = "30.0"))
	float HuntReliefDuration = 7.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Hunt Pacing",
		meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HuntReliefNoiseThreshold = 0.65f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Monster|Hunt Pacing")
	float HuntPressure = 0.0f;

	// Once per area search, the monster can leave and double back on foot.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|False Departure")
	bool bUseFalseDeparture = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|False Departure",
		meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FalseDepartureChance = 0.30f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|False Departure",
		meta = (ClampMin = "0.5", ClampMax = "8.0"))
	float FalseDeparturePauseSeconds = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|False Departure",
		meta = (ClampMin = "250.0", ClampMax = "1600.0"))
	float FalseDepartureRadius = 700.0f;

	// ---------------- AUDIO ----------------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Monster|Audio")
	TObjectPtr<UAudioComponent> VoiceComponent;

	// Random voicelines played while the monster is moving.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Audio")
	TArray<TObjectPtr<USoundBase>> VoiceLines;

	// Random voicelines played the moment the monster spots the player.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Audio")
	TArray<TObjectPtr<USoundBase>> SpottedVoiceLines;

	// Optional breathing, whisper, or movement cues played when stalking begins.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Audio")
	TArray<TObjectPtr<USoundBase>> StalkCueSounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Audio", meta = (ClampMin = "0.0"))
	float StalkCueCooldown = 12.0f;

	// Minimum seconds between "spotted" voicelines.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Audio", meta = (ClampMin = "0.0"))
	float SpottedVoiceCooldown = 6.0f;

	// Random footstep sounds played while the monster is moving.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Audio")
	TArray<TObjectPtr<USoundBase>> FootstepSounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Audio")
	TObjectPtr<USoundAttenuation> AudioAttenuation;

	// Seconds between footsteps while walking / chasing.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Audio", meta = (ClampMin = "0.1"))
	float WalkFootstepInterval = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Audio", meta = (ClampMin = "0.1"))
	float ChaseFootstepInterval = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Audio", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float FootstepVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Audio")
	float VoiceMinInterval = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Audio")
	float VoiceMaxInterval = 10.0f;

	// ------------- TENSION (heartbeat) -------------

	// Looping 2D heartbeat. Turn on "Looping" in the sound asset.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Tension")
	TObjectPtr<USoundBase> HeartbeatSound;

	// Heartbeat starts fading in when the monster is closer than this.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Tension", meta = (ClampMin = "100.0"))
	float TensionMaxDistance = 1500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Tension", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float HeartbeatMaxVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Tension", meta = (ClampMin = "0.5", ClampMax = "2.0"))
	float HeartbeatMinPitch = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Tension", meta = (ClampMin = "0.5", ClampMax = "2.0"))
	float HeartbeatMaxPitch = 1.4f;

	// Minimum tension while chasing / attacking / inspecting a hiding spot.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Tension", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ChaseMinTension = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Tension", meta = (ClampMin = "0.1"))
	float TensionInterpSpeed = 2.0f;

	// ------------- HAPTICS (phone vibration) -------------

	// Optional. Leave empty and the monster builds default vibrations in C++.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Haptics")
	TObjectPtr<UHapticFeedbackEffect_Base> SpottedHaptic;

	// Pulsed repeatedly during a chase.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Haptics")
	TObjectPtr<UHapticFeedbackEffect_Base> ChaseHaptic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Haptics")
	TObjectPtr<UHapticFeedbackEffect_Base> DeathHaptic;

	// Seconds between chase pulses (shorter when the monster is close).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Haptics", meta = (ClampMin = "0.2"))
	float ChaseHapticInterval = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Haptics", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float HapticScale = 1.0f;

	// Hook this to a Vibration toggle in your settings menu.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Haptics")
	bool bHapticsEnabled = true;

	UFUNCTION(BlueprintCallable, Category = "Monster|Haptics")
	void SetHapticsEnabled(bool bEnabled) { bHapticsEnabled = bEnabled; }

	// ---------------------------------------

	// These are the Normal difficulty baseline values.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Movement")
	float WalkSpeed = 150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Movement")
	float ChaseSpeed = 400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Combat")
	float AttackDistance = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Combat")
	float AttackWindup = 0.6f;

	// During the windup the player may drift this much farther away
	// (multiplier on AttackDistance) before the attack is cancelled.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Combat")
	float AttackRangeLeeway = 1.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Vision")
	float SightDistance = 1500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Vision")
	float FieldOfView = 110.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Vision")
	float ChaseFieldOfView = 160.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Vision")
	float CloseAwarenessDistance = 200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Vision")
	float LoseSightDelay = 1.2f;

	// Seconds of continuous sight (at medium range) before the monster
	// notices the player. 0 = notice instantly (old behaviour).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Vision")
	float DetectionTime = 0.3f;

	// Seconds for the awareness meter to drain from full to empty.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Vision")
	float DetectionDecayTime = 1.5f;

	// Sight distance multiplier while the player is crouched.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Vision")
	float CrouchSightMultiplier = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Patrol")
	float PatrolWaitTime = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Patrol")
	float PatrolTravelTimeout = 15.0f;

	// Visit patrol points in random order instead of sequentially.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Patrol")
	bool bRandomizePatrol = false;

	// Used when no valid patrol points exist: wander around the start location.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Patrol")
	float PatrolWanderRadius = 1500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Search")
	float SearchDuration = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Search")
	float SearchRadius = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Search")
	float SearchTravelTimeout = 10.0f;

	// After losing the player, the monster first checks this far ahead
	// of where the player was last seen heading.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Search")
	float SearchLeadDistance = 450.0f;

	// A remembered hiding place may be checked when it is near the current search area.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Search", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RememberedSpotSearchChance = 0.35f;

	// Weak sounds below this normalized strength are ignored by the monster.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Hearing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float NoiseInvestigationThreshold = 0.1f;

	// Stalking keeps pressure on a partly noticed player without immediately starting a chase.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Stealth", meta = (ClampMin = "0.1"))
	float StalkDuration = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Stealth", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StalkAwarenessThreshold = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Stealth", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StalkMinTension = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Doors")
	float DoorCheckDistance = 160.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Doors")
	float DoorReactionDelay = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Doors")
	float DoorWaitTimeout = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Doors")
	float DoorPassThroughDistance = 220.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Doors")
	float DoorPassTimeout = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Movement")
	float StuckCheckTime = 2.0f;

	// Last resort when repeatedly stuck: snap to the nearest navmesh point,
	// only while the monster is not visible on screen.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Movement")
	bool bAllowUnstuckTeleport = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Hiding")
	float WitnessMemoryTime = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Hiding")
	float InspectDistance = 80.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Hiding")
	float InspectDuration = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Hiding")
	float InspectTravelTimeout = 15.0f;

	// Add this actor tag to bench hiding spots that use the kneel-and-drag capture.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Hiding")
	FName BenchHidingSpotTag = TEXT("Bench");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Capture")
	TObjectPtr<UAnimSequence> BenchKneelDragAnimation = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Capture|Animation")
	TObjectPtr<UAnimMontage> DungeonCatchMontage;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Capture|Animation")
	TObjectPtr<UAnimMontage> BenchCatchMontage;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Capture|Animation")
	TObjectPtr<UAnimMontage> ForestCatchMontage;

	// Shared sequence for normal and bench grabs. Takes priority over their montages.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Capture|Animation")
	TObjectPtr<UAnimSequence> DungeonCatchSequence;

	// Optional bench sequence when there is no shared Dungeon Catch Sequence.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Capture|Animation")
	TObjectPtr<UAnimSequence> BenchCatchSequence;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Capture|Animation")
	TObjectPtr<UAnimSequence> ForestCatchSequence;

	// Must match a Slot node on the monster's final Animation Blueprint pose path.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Capture|Animation")
	FName CaptureSequenceSlot = TEXT("DefaultSlot");

	// Optional one-shot clip played from the monster when a dungeon or bench catch starts.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Capture|Audio")
	TObjectPtr<USoundBase> CatchVoiceLine;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Capture|Animation")
	FName BenchFallbackSlot = TEXT("DefaultSlot");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Capture|Camera")
	FName CaptureHandSocket = TEXT("hand_r");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Capture|Camera")
	FVector CaptureHandOffset = FVector(0.f, 0.f, 15.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Vision")
	FName HiddenPlayerTag = TEXT("Hiding");

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Monster|Patrol")
	TArray<TObjectPtr<AActor>> PatrolPoints;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Activation")
	bool bStartEnabled = true;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Monster|State")
	EMainMonsterState State = EMainMonsterState::Disabled;

	UFUNCTION(BlueprintCallable, Category = "Monster")
	void SetMonsterEnabled(bool bEnabled);

	UFUNCTION(BlueprintImplementableEvent, Category = "Monster|Combat")
	void OnAttackStarted();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	AAIController* GetMonsterController() const;

	void ChangeState(EMainMonsterState NewState);

	bool IsPlayerHidden() const;
	bool CanSeePlayer() const;
	bool CanReachPlayerForAttack(float RangeScale = 1.0f) const;
	float GetEffectiveSightDistance() const;

	bool CanSeeHidingEntrance(
		AHorrorHidingSpot* Spot,
		AExpHorrorCharacter* Player
	) const;

	// Returns true once the monster has fully noticed the player.
	bool UpdateAwareness(bool bSeen, float DeltaTime);

	bool ProjectToNavigation(
		const FVector& Input,
		FVector& Output,
		const FVector& Extent
	) const;

	bool PickRandomNavPoint(
		const FVector& Origin,
		float Radius,
		FVector& Output
	) const;

	void MoveTowards(const FVector& Destination, float Now);

	void AdvancePatrol();
	void UpdatePatrol(float Now);
	void UpdateWander(float Now);
	void UpdateChase(float Now, bool bVisible);

	void UpdateHuntPressure(float DeltaTime, bool bSeen);
	void EndAreaSearch(float Now);
	bool TryStartFalseDeparture(float Now);
	bool UpdateFalseDeparture(float Now);
	void FinishFalseDeparture(float Now, bool bReturned);
	bool ChooseReturnInspection(float Now);
	void ChooseSearchPoint(float Now);
	void UpdateSearch(float Now, float DeltaTime);
	void UpdateStalk(float Now, float DeltaTime);

	void ClearDoor();
	bool UpdateDoor(float Now);

	void UpdateStuckRecovery(float Now);
	bool TryUnstuckTeleport();

	// Abandons the current movement goal and picks a sensible next step
	// for the current state (used by every stuck / unreachable path).
	void GiveUpCurrentGoal(float Now);

	void UpdateAttack(float Now);
	void UpdateHidingInspection(float Now);
	void CapturePlayer(APawn* Player, bool bBenchCapture = false);

	void CacheDifficultyBaseline();
	void ApplySelectedDifficulty();
	void SanitizeSettings();

	// Footsteps + random voicelines while moving.
	void UpdateMonsterAudio(float DeltaTime);
	USoundBase* SelectRandomSound(
		const TArray<TObjectPtr<USoundBase>>& Sounds,
		int32& LastIndex
	);
	void StopFootstepAudio();
	void PlaySpottedVoiceLine();
	void PlayStalkCue();
	void UpdateTension(float DeltaTime);
	void StopHeartbeat();
	void PlayHaptic(UHapticFeedbackEffect_Base* Effect);
	UHapticFeedbackEffect_Base* MakeHapticCurve(float Duration, float Amplitude);

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> HeartbeatComponent = nullptr;

	float CurrentTension = 0.0f;
	float NextChaseHapticAt = 0.0f;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> ActiveFootstepAudio = nullptr;

	// Persists across day resets and can be included by SaveGame archives.
	UPROPERTY(SaveGame)
	TArray<FName> RememberedHidingSpotNames;

	bool bDifficultyBaselineCached = false;

	float BaseWalkSpeed = 150.0f;
	float BaseChaseSpeed = 400.0f;
	float BaseSightDistance = 1500.0f;
	float BaseAttackWindup = 0.6f;
	float BaseSearchDuration = 10.0f;

	float EffectiveDetectionTime = 0.3f;

	TWeakObjectPtr<APawn> PlayerTarget;
	TWeakObjectPtr<AHorrorLockedDoor> PendingDoor;
	TWeakObjectPtr<AHorrorHidingSpot> WitnessedSpot;
	TWeakObjectPtr<AHorrorHidingSpot> SearchHidingSpot;

	FTransform DayStartTransform = FTransform::Identity;

	UPROPERTY(Transient)
	TSubclassOf<UAnimInstance> DayStartAnimClass;

	FVector LastSeenLocation = FVector::ZeroVector;
	FVector LastSeenVelocity = FVector::ZeroVector;
	FVector SearchDestination = FVector::ZeroVector;
	FVector SearchLeadPoint = FVector::ZeroVector;
	FVector WanderDestination = FVector::ZeroVector;
	FVector LastMoveGoal = FVector::ZeroVector;

	FVector DoorExit = FVector::ZeroVector;
	FVector DoorCrossingPoint = FVector::ZeroVector;
	FVector DoorDirection = FVector::ZeroVector;
	FVector ProgressLocation = FVector::ZeroVector;

	TArray<FVector> VisitedSearchPoints;

	int32 PatrolIndex = 0;
	int32 StuckRetries = 0;
	int32 StuckSkips = 0;
	int32 MoveFailCount = 0;
	int32 DoorAttempts = 0;
	int32 LastVoiceIndex = -1;
	int32 LastSpottedVoiceIndex = -1;
	int32 LastStalkCueIndex = -1;

	float StateStartedAt = 0.0f;
	float NextMoveAt = 0.0f;
	float LastSeenAt = -1000.0f;
	float WaitUntil = 0.0f;

	float SearchEndAt = 0.0f;
	float SearchPointStartedAt = 0.0f;
	float SearchWaitUntil = 0.0f;

	float DoorStartedAt = 0.0f;
	float DoorRetryAt = 0.0f;
	float DoorPassStartedAt = 0.0f;

	float NextProgressCheckAt = 0.0f;
	float InspectionStartedAt = -1.0f;

	float Awareness = 0.0f;
	float LastStuckSkipAt = -1000.0f;
	float LastNoiseStrength = 0.5f;
	float LastNoiseRetargetAt = -1000.0f;
	float HuntReliefUntil = -1000.0f;

	enum class EFalseDeparturePhase : uint8 { None, Leaving, Listening, Returning };
	EFalseDeparturePhase FalseDeparturePhase = EFalseDeparturePhase::None;
	bool bTriedFalseDeparture = false;
	FVector FalseDepartureOrigin = FVector::ZeroVector;
	FVector FalseDepartureDestination = FVector::ZeroVector;
	float FalseDepartureDeadline = 0.0f;

	float FootstepTimer = 0.0f;
	float VoiceTimer = 0.0f;
	float LastSpottedVoiceAt = -1000.0f;
	float LastStalkCueAt = -1000.0f;

	bool bPlayerCaught = false;
	bool bHasMoveGoal = false;
	bool bWaitingAtPatrol = false;
	bool bSearchingArea = false;
	bool bSearchWaiting = false;
	bool bDoorRequested = false;
	bool bDoorPassing = false;
	bool bSuspicious = false;
	bool bHasSearchLead = false;
	bool bHasWanderDestination = false;
};
