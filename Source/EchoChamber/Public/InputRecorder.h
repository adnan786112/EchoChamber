// Copyright 2024 Echo Chamber. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InputRecorder.generated.h"

/**
 * FInputSnapshot
 * 
 * A single frame of recorded player input.
 * Stores everything needed to perfectly replay player behavior.
 */
USTRUCT(BlueprintType)
struct FInputSnapshot
{
	GENERATED_BODY()

	/** Timestamp relative to recording start */
	UPROPERTY(BlueprintReadOnly, Category = "Echo|Recording")
	float Timestamp = 0.0f;

	/** Movement input (raw WASD/Arrow values) */
	UPROPERTY(BlueprintReadOnly, Category = "Echo|Recording")
	FVector2D MoveInput = FVector2D::ZeroVector;

	/** World-space aim direction (normalized) */
	UPROPERTY(BlueprintReadOnly, Category = "Echo|Recording")
	FVector AimDirection = FVector::ForwardVector;

	/** Whether fire button was held this frame */
	UPROPERTY(BlueprintReadOnly, Category = "Echo|Recording")
	bool bIsFiring = false;

	/** World position of the player at this frame */
	UPROPERTY(BlueprintReadOnly, Category = "Echo|Recording")
	FVector WorldPosition = FVector::ZeroVector;

	/** World rotation of the player at this frame */
	UPROPERTY(BlueprintReadOnly, Category = "Echo|Recording")
	FRotator WorldRotation = FRotator::ZeroRotator;
};

/**
 * FRecordedCycle
 * 
 * A complete recording of one cycle (default 10 seconds) of player input.
 * This gets handed off to a clone for replay.
 */
USTRUCT(BlueprintType)
struct FRecordedCycle
{
	GENERATED_BODY()

	/** All snapshots in this cycle */
	UPROPERTY(BlueprintReadOnly, Category = "Echo|Recording")
	TArray<FInputSnapshot> Snapshots;

	/** Total duration of this cycle */
	UPROPERTY(BlueprintReadOnly, Category = "Echo|Recording")
	float Duration = 0.0f;

	/** World position where this cycle started (clone spawns here) */
	UPROPERTY(BlueprintReadOnly, Category = "Echo|Recording")
	FVector StartPosition = FVector::ZeroVector;

	/** World rotation where this cycle started */
	UPROPERTY(BlueprintReadOnly, Category = "Echo|Recording")
	FRotator StartRotation = FRotator::ZeroRotator;

	/** Is this a valid cycle with enough data? */
	bool IsValid() const { return Snapshots.Num() > 10; }
};

/**
 * UInputRecorder
 * 
 * Component that records player input every frame into cycles.
 * Each cycle is a fixed time window (default 10s).
 * When a cycle ends, it's stored and a new one begins.
 * Completed cycles are consumed by the CloneSpawner to create enemy clones.
 */
UCLASS(ClassGroup = (EchoChamber), meta = (BlueprintSpawnableComponent))
class ECHOCHAMBER_API UInputRecorder : public UActorComponent
{
	GENERATED_BODY()

public:
	UInputRecorder();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ==================== PUBLIC API ====================

	/** Start recording (called by GameMode when game begins) */
	UFUNCTION(BlueprintCallable, Category = "Echo|Recording")
	void StartRecording();

	/** Stop recording */
	UFUNCTION(BlueprintCallable, Category = "Echo|Recording")
	void StopRecording();

	/** Get and consume the next completed cycle (returns false if none available) */
	UFUNCTION(BlueprintCallable, Category = "Echo|Recording")
	bool ConsumeNextCycle(FRecordedCycle& OutCycle);

	/** Get number of completed cycles waiting to be consumed */
	UFUNCTION(BlueprintCallable, Category = "Echo|Recording")
	int32 GetPendingCycleCount() const { return CompletedCycles.Num(); }

	/** Is currently recording? */
	UFUNCTION(BlueprintCallable, Category = "Echo|Recording")
	bool IsRecording() const { return bIsRecording; }

	/** Get time remaining in current cycle */
	UFUNCTION(BlueprintCallable, Category = "Echo|Recording")
	float GetCurrentCycleTimeRemaining() const;

	/** Get progress through current cycle (0-1) */
	UFUNCTION(BlueprintCallable, Category = "Echo|Recording")
	float GetCurrentCycleProgress() const;

	/** Reset all recordings */
	UFUNCTION(BlueprintCallable, Category = "Echo|Recording")
	void ResetAll();

protected:
	virtual void BeginPlay() override;

private:
	// ==================== SETTINGS ====================

	/** Duration of each recording cycle in seconds */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Recording", meta = (AllowPrivateAccess = "true"))
	float CycleDuration = 10.0f;

	/** Minimum snapshots per second (for performance - we don't need 120fps recording) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Recording", meta = (AllowPrivateAccess = "true"))
	float RecordingRate = 60.0f;

	// ==================== RUNTIME STATE ====================

	bool bIsRecording = false;
	float CurrentCycleTime = 0.0f;
	float RecordInterval = 0.0f;
	float TimeSinceLastRecord = 0.0f;

	/** Current cycle being recorded */
	FRecordedCycle CurrentCycle;

	/** Completed cycles waiting to be consumed by CloneSpawner */
	TArray<FRecordedCycle> CompletedCycles;

	// ==================== INTERNAL ====================

	void RecordSnapshot();
	void FinishCurrentCycle();
	void BeginNewCycle();
};
