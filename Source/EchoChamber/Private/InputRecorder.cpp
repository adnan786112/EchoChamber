// Copyright 2024 Echo Chamber. All Rights Reserved.

#include "InputRecorder.h"
#include "EchoChamberPlayerCharacter.h"
#include "EchoChamber.h"

UInputRecorder::UInputRecorder()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UInputRecorder::BeginPlay()
{
	Super::BeginPlay();

	RecordInterval = (RecordingRate > 0.0f) ? (1.0f / RecordingRate) : 0.0f;
}

void UInputRecorder::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bIsRecording) return;

	CurrentCycleTime += DeltaTime;
	TimeSinceLastRecord += DeltaTime;

	// Record at fixed interval for consistent playback
	if (TimeSinceLastRecord >= RecordInterval)
	{
		RecordSnapshot();
		TimeSinceLastRecord = 0.0f;
	}

	// Check if cycle is complete
	if (CurrentCycleTime >= CycleDuration)
	{
		FinishCurrentCycle();
		BeginNewCycle();
	}
}

// ==================== PUBLIC API ====================

void UInputRecorder::StartRecording()
{
	if (bIsRecording) return;

	bIsRecording = true;
	BeginNewCycle();

	UE_LOG(LogEchoChamber, Log, TEXT("InputRecorder: Started recording. Cycle duration: %.1fs"), CycleDuration);
}

void UInputRecorder::StopRecording()
{
	if (!bIsRecording) return;

	bIsRecording = false;

	// Finish current cycle if it has enough data
	if (CurrentCycle.IsValid())
	{
		FinishCurrentCycle();
	}

	UE_LOG(LogEchoChamber, Log, TEXT("InputRecorder: Stopped recording. %d cycles pending."), CompletedCycles.Num());
}

bool UInputRecorder::ConsumeNextCycle(FRecordedCycle& OutCycle)
{
	if (CompletedCycles.Num() == 0) return false;

	// Take the oldest cycle (FIFO)
	OutCycle = CompletedCycles[0];
	CompletedCycles.RemoveAt(0);
	return true;
}

float UInputRecorder::GetCurrentCycleTimeRemaining() const
{
	return FMath::Max(0.0f, CycleDuration - CurrentCycleTime);
}

float UInputRecorder::GetCurrentCycleProgress() const
{
	return (CycleDuration > 0.0f) ? FMath::Clamp(CurrentCycleTime / CycleDuration, 0.0f, 1.0f) : 0.0f;
}

void UInputRecorder::ResetAll()
{
	bIsRecording = false;
	CurrentCycleTime = 0.0f;
	TimeSinceLastRecord = 0.0f;
	CurrentCycle = FRecordedCycle();
	CompletedCycles.Empty();

	UE_LOG(LogEchoChamber, Log, TEXT("InputRecorder: Reset all recordings."));
}

// ==================== INTERNAL ====================

void UInputRecorder::RecordSnapshot()
{
	AEchoChamberPlayerCharacter* Player = Cast<AEchoChamberPlayerCharacter>(GetOwner());
	if (!Player) return;

	FInputSnapshot Snapshot;
	Snapshot.Timestamp = CurrentCycleTime;
	Snapshot.MoveInput = Player->GetCurrentMoveInput();
	Snapshot.AimDirection = Player->GetAimDirection();
	Snapshot.bIsFiring = Player->IsFiring();
	Snapshot.WorldPosition = Player->GetActorLocation();
	Snapshot.WorldRotation = Player->GetActorRotation();

	CurrentCycle.Snapshots.Add(Snapshot);
}

void UInputRecorder::FinishCurrentCycle()
{
	CurrentCycle.Duration = CurrentCycleTime;

	if (CurrentCycle.IsValid())
	{
		CompletedCycles.Add(CurrentCycle);
		UE_LOG(LogEchoChamber, Log, TEXT("InputRecorder: Cycle completed. %d snapshots, %.2fs duration. Total pending: %d"),
			CurrentCycle.Snapshots.Num(), CurrentCycle.Duration, CompletedCycles.Num());
	}
}

void UInputRecorder::BeginNewCycle()
{
	CurrentCycle = FRecordedCycle();
	CurrentCycleTime = 0.0f;
	TimeSinceLastRecord = 0.0f;

	// Record starting position
	if (AActor* Owner = GetOwner())
	{
		CurrentCycle.StartPosition = Owner->GetActorLocation();
		CurrentCycle.StartRotation = Owner->GetActorRotation();
	}
}
