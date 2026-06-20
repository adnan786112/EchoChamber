// Copyright 2024 Echo Chamber. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InputRecorder.h"
#include "CloneSpawner.generated.h"

class AEchoChamberClone;
class AEchoChamberPlayerCharacter;

/** Delegate fired when a new clone spawns (for HUD/VFX) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCloneSpawned, AEchoChamberClone*, NewClone);

/** Delegate fired when a clone is destroyed (for score) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCloneDestroyed, AEchoChamberClone*, DestroyedClone);

/** Delegate fired when a new cycle begins (for HUD countdown) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNewCycleBegin, int32, CycleNumber);

/**
 * ACloneSpawner
 * 
 * Manages the clone lifecycle:
 * - Monitors the player's InputRecorder for completed cycles
 * - Spawns clones when cycles complete
 * - Tracks all active clones
 * - Handles clone pooling for performance
 * - Escalates difficulty by modifying clone properties over time
 * 
 * Place ONE of these in the level. It auto-finds the player on BeginPlay.
 */
UCLASS()
class ECHOCHAMBER_API ACloneSpawner : public AActor
{
	GENERATED_BODY()

public:
	ACloneSpawner();

	virtual void Tick(float DeltaTime) override;

	// ==================== PUBLIC API ====================

	/** Start the spawning system */
	UFUNCTION(BlueprintCallable, Category = "Echo|Spawner")
	void StartSpawning();

	/** Stop spawning new clones */
	UFUNCTION(BlueprintCallable, Category = "Echo|Spawner")
	void StopSpawning();

	/** Destroy all active clones */
	UFUNCTION(BlueprintCallable, Category = "Echo|Spawner")
	void DestroyAllClones();

	/** Get count of currently alive clones */
	UFUNCTION(BlueprintCallable, Category = "Echo|Spawner")
	int32 GetActiveCloneCount() const;

	/** Get total clones spawned this session */
	UFUNCTION(BlueprintCallable, Category = "Echo|Spawner")
	int32 GetTotalClonesSpawned() const { return TotalClonesSpawned; }

	/** Get current generation (cycle number) */
	UFUNCTION(BlueprintCallable, Category = "Echo|Spawner")
	int32 GetCurrentGeneration() const { return CurrentGeneration; }

	/** Reset everything for a new game */
	UFUNCTION(BlueprintCallable, Category = "Echo|Spawner")
	void ResetSpawner();

	// ==================== EVENTS ====================

	/** Fired when a new clone spawns */
	UPROPERTY(BlueprintAssignable, Category = "Echo|Spawner")
	FOnCloneSpawned OnCloneSpawned;

	/** Fired when a clone is destroyed */
	UPROPERTY(BlueprintAssignable, Category = "Echo|Spawner")
	FOnCloneDestroyed OnCloneDestroyed;

	/** Fired at the start of each new cycle */
	UPROPERTY(BlueprintAssignable, Category = "Echo|Spawner")
	FOnNewCycleBegin OnNewCycleBegin;

protected:
	virtual void BeginPlay() override;

private:
	// ==================== SETTINGS ====================

	/** Clone character class to spawn */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Spawner", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<AEchoChamberClone> CloneClass;

	/** Maximum number of active clones at once (performance cap) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Spawner", meta = (AllowPrivateAccess = "true"))
	int32 MaxActiveClones = 20;

	/** Speed multiplier increase per generation (makes later clones slightly faster) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Spawner", meta = (AllowPrivateAccess = "true"))
	float SpeedEscalationPerGen = 0.03f;

	/** Maximum speed multiplier cap */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Spawner", meta = (AllowPrivateAccess = "true"))
	float MaxSpeedMultiplier = 1.5f;

	/** Spawn offset (vertical, so clone doesn't clip into ground) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Spawner", meta = (AllowPrivateAccess = "true"))
	float SpawnZOffset = 0.0f;

	/** Delay after cycle completes before clone spawns (for warning VFX) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Spawner", meta = (AllowPrivateAccess = "true"))
	float SpawnDelay = 0.5f;

	// ==================== RUNTIME STATE ====================

	bool bIsActive = false;
	int32 CurrentGeneration = 0;
	int32 TotalClonesSpawned = 0;

	/** All currently active clones */
	UPROPERTY()
	TArray<AEchoChamberClone*> ActiveClones;

	/** Cycles waiting to spawn (after delay) */
	struct FPendingSpawn
	{
		FRecordedCycle Cycle;
		float DelayRemaining;
		int32 Generation;
	};
	TArray<FPendingSpawn> PendingSpawns;

	/** Cached reference to player */
	UPROPERTY()
	AEchoChamberPlayerCharacter* CachedPlayer;

	// ==================== INTERNAL ====================

	void CheckForCompletedCycles();
	void ProcessPendingSpawns(float DeltaTime);
	void SpawnCloneFromCycle(const FRecordedCycle& Cycle, int32 Generation);
	void CleanupDeadClones();
	float GetSpeedMultiplierForGeneration(int32 Gen) const;
	AEchoChamberPlayerCharacter* FindPlayer() const;
};
