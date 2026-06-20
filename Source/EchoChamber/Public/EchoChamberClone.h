// Copyright 2024 Echo Chamber. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputRecorder.h"
#include "EchoChamberClone.generated.h"

/**
 * AEchoChamberClone
 * 
 * An enemy clone that replays a recorded cycle of the player's input.
 * Spawns at the position the player was at the start of the recorded cycle,
 * then faithfully replays movement and firing for the cycle's duration.
 * After the cycle ends, the clone loops its recording indefinitely.
 * 
 * Visual: Glitchy, distorted version of the player mesh with a red/dark tint.
 */
UCLASS()
class ECHOCHAMBER_API AEchoChamberClone : public ACharacter
{
	GENERATED_BODY()

public:
	AEchoChamberClone();

	virtual void Tick(float DeltaTime) override;

	// ==================== PUBLIC API ====================

	/** Initialize this clone with recorded cycle data */
	UFUNCTION(BlueprintCallable, Category = "Echo|Clone")
	void InitializeWithCycle(const FRecordedCycle& Cycle);

	/** Start replaying the recorded cycle */
	UFUNCTION(BlueprintCallable, Category = "Echo|Clone")
	void StartReplay();

	/** Stop replay and freeze clone */
	UFUNCTION(BlueprintCallable, Category = "Echo|Clone")
	void StopReplay();

	/** Apply damage to this clone */
	UFUNCTION(BlueprintCallable, Category = "Echo|Clone")
	void TakeDamageCustom(float DamageAmount);

	/** Is this clone alive? */
	UFUNCTION(BlueprintCallable, Category = "Echo|Clone")
	bool IsAlive() const { return CurrentHealth > 0.0f; }

	/** Is this clone actively replaying? */
	UFUNCTION(BlueprintCallable, Category = "Echo|Clone")
	bool IsReplaying() const { return bIsReplaying; }

	/** Get the clone's generation number (how many cycles old it is) */
	UFUNCTION(BlueprintCallable, Category = "Echo|Clone")
	int32 GetGeneration() const { return Generation; }

	/** Set the generation number */
	UFUNCTION(BlueprintCallable, Category = "Echo|Clone")
	void SetGeneration(int32 InGeneration) { Generation = InGeneration; }

protected:
	virtual void BeginPlay() override;

private:
	// ==================== SETTINGS ====================

	/** Clone health */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Clone", meta = (AllowPrivateAccess = "true"))
	float MaxHealth = 30.0f;

	/** Speed multiplier (clones can be slightly faster/slower for variety) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Clone", meta = (AllowPrivateAccess = "true"))
	float SpeedMultiplier = 1.0f;

	/** Damage dealt to player on contact */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Clone", meta = (AllowPrivateAccess = "true"))
	float ContactDamage = 10.0f;

	/** Whether clone loops its recording after finishing */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Clone", meta = (AllowPrivateAccess = "true"))
	bool bLoopReplay = true;

	/** Projectile class for clone to fire */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Clone", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<AActor> CloneProjectileClass;

	/** Fire rate for clone (shots per second) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Clone", meta = (AllowPrivateAccess = "true"))
	float FireRate = 8.0f;

	/** Muzzle offset from center */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Clone", meta = (AllowPrivateAccess = "true"))
	float MuzzleOffset = 50.0f;

	/** Glitch intensity (drives visual effects - higher = more distorted) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Clone|Visual", meta = (AllowPrivateAccess = "true"))
	float GlitchIntensity = 1.0f;

	// ==================== RUNTIME STATE ====================

	FRecordedCycle RecordedCycle;
	bool bIsReplaying = false;
	float CurrentPlaybackTime = 0.0f;
	float CurrentHealth = 0.0f;
	float FireCooldown = 0.0f;
	int32 Generation = 0;
	int32 CurrentSnapshotIndex = 0;

	// ==================== INTERNAL ====================

	void ProcessReplay(float DeltaTime);
	FInputSnapshot InterpolateSnapshot(float Time) const;
	void ApplySnapshot(const FInputSnapshot& Snapshot, float DeltaTime);
	void FireProjectile(const FVector& Direction);
	void OnCloneDeath();

	/** Called when clone overlaps player */
	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
