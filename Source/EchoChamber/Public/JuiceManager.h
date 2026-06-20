// Copyright 2024 Echo Chamber. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "JuiceManager.generated.h"

class UCameraComponent;
class UAudioComponent;

/**
 * UJuiceManager
 * 
 * Handles all game "juice" — the visceral feedback that makes the game FEEL good:
 * - Screen shake (on fire, on hit, on clone spawn)
 * - Hit freeze/pause (brief time dilation on kills)
 * - Chromatic aberration pulses
 * - Audio tempo scaling (music speeds up as clones increase)
 * - Camera zoom pulses
 * - Damage flash (vignette)
 * 
 * Attach to the Player Character or place on a dedicated "Juice" actor in the level.
 * All effects are tunable via UPROPERTY.
 */
UCLASS(ClassGroup = (EchoChamber), meta = (BlueprintSpawnableComponent))
class ECHOCHAMBER_API UJuiceManager : public UActorComponent
{
	GENERATED_BODY()

public:
	UJuiceManager();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ==================== PUBLIC TRIGGERS ====================

	/** Trigger screen shake when player fires */
	UFUNCTION(BlueprintCallable, Category = "Echo|Juice")
	void OnPlayerFire();

	/** Trigger screen shake when player takes damage */
	UFUNCTION(BlueprintCallable, Category = "Echo|Juice")
	void OnPlayerHit();

	/** Trigger hit freeze when a clone is killed */
	UFUNCTION(BlueprintCallable, Category = "Echo|Juice")
	void OnCloneKilled();

	/** Trigger warning effect when new clone is about to spawn */
	UFUNCTION(BlueprintCallable, Category = "Echo|Juice")
	void OnCloneSpawnWarning();

	/** Trigger spawn effect when clone appears */
	UFUNCTION(BlueprintCallable, Category = "Echo|Juice")
	void OnCloneSpawned();

	/** Update tension level based on active clone count (affects music/ambience) */
	UFUNCTION(BlueprintCallable, Category = "Echo|Juice")
	void SetTensionLevel(float Level);

	/** Get current tension (0 = calm, 1 = maximum chaos) */
	UFUNCTION(BlueprintCallable, Category = "Echo|Juice")
	float GetTensionLevel() const { return CurrentTension; }

	/** Trigger death sequence effects */
	UFUNCTION(BlueprintCallable, Category = "Echo|Juice")
	void OnPlayerDeath();

protected:
	virtual void BeginPlay() override;

private:
	// ==================== SCREEN SHAKE SETTINGS ====================

	/** Shake intensity when firing */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Juice|Shake", meta = (AllowPrivateAccess = "true"))
	float FireShakeIntensity = 0.5f;

	/** Shake duration when firing */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Juice|Shake", meta = (AllowPrivateAccess = "true"))
	float FireShakeDuration = 0.05f;

	/** Shake intensity when taking damage */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Juice|Shake", meta = (AllowPrivateAccess = "true"))
	float HitShakeIntensity = 3.0f;

	/** Shake duration when taking damage */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Juice|Shake", meta = (AllowPrivateAccess = "true"))
	float HitShakeDuration = 0.2f;

	/** Shake intensity when clone spawns */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Juice|Shake", meta = (AllowPrivateAccess = "true"))
	float SpawnShakeIntensity = 2.0f;

	/** Shake duration when clone spawns */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Juice|Shake", meta = (AllowPrivateAccess = "true"))
	float SpawnShakeDuration = 0.3f;

	/** Death shake intensity */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Juice|Shake", meta = (AllowPrivateAccess = "true"))
	float DeathShakeIntensity = 5.0f;

	/** Death shake duration */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Juice|Shake", meta = (AllowPrivateAccess = "true"))
	float DeathShakeDuration = 0.5f;

	// ==================== HIT FREEZE SETTINGS ====================

	/** Time dilation on clone kill (lower = more freeze) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Juice|HitFreeze", meta = (AllowPrivateAccess = "true", ClampMin = "0.01", ClampMax = "1.0"))
	float KillTimeDilation = 0.05f;

	/** Duration of hit freeze in real seconds */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Juice|HitFreeze", meta = (AllowPrivateAccess = "true"))
	float KillFreezeDuration = 0.08f;

	/** Time dilation on player death */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Juice|HitFreeze", meta = (AllowPrivateAccess = "true"))
	float DeathTimeDilation = 0.1f;

	/** Duration of death slow-mo */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Juice|HitFreeze", meta = (AllowPrivateAccess = "true"))
	float DeathSlowDuration = 1.0f;

	// ==================== AUDIO SETTINGS ====================

	/** Base music pitch (1.0 = normal) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Juice|Audio", meta = (AllowPrivateAccess = "true"))
	float BaseMusicPitch = 1.0f;

	/** Max music pitch at maximum tension */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Juice|Audio", meta = (AllowPrivateAccess = "true"))
	float MaxMusicPitch = 1.4f;

	/** How quickly tension affects pitch (smoothing) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Juice|Audio", meta = (AllowPrivateAccess = "true"))
	float PitchLerpSpeed = 2.0f;

	/** Reference to the music audio component (set in Blueprint) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Juice|Audio", meta = (AllowPrivateAccess = "true"))
	UAudioComponent* MusicComponent;

	// ==================== CAMERA PULSE SETTINGS ====================

	/** Camera FOV pulse amount on clone spawn */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Juice|Camera", meta = (AllowPrivateAccess = "true"))
	float SpawnFOVPulse = 5.0f;

	/** Camera FOV pulse recovery speed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Juice|Camera", meta = (AllowPrivateAccess = "true"))
	float FOVRecoverySpeed = 8.0f;

	// ==================== RUNTIME STATE ====================

	float CurrentShakeIntensity = 0.0f;
	float ShakeTimeRemaining = 0.0f;
	float CurrentTension = 0.0f;
	float TargetTension = 0.0f;
	float CurrentMusicPitch = 1.0f;
	float TimeDilationTimer = 0.0f;
	float TargetTimeDilation = 1.0f;
	float FOVOffset = 0.0f;
	float BaseFOV = 90.0f;

	// ==================== INTERNAL ====================

	void ApplyScreenShake(float Intensity, float Duration);
	void UpdateScreenShake(float DeltaTime);
	void UpdateTimeDilation(float DeltaTime);
	void UpdateAudioPitch(float DeltaTime);
	void UpdateCameraFOV(float DeltaTime);
	void SetTimeDilationBrief(float Dilation, float Duration);
};
