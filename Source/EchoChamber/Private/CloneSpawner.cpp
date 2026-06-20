// Copyright 2024 Echo Chamber. All Rights Reserved.

#include "CloneSpawner.h"
#include "EchoChamberClone.h"
#include "EchoChamberPlayerCharacter.h"
#include "InputRecorder.h"
#include "EchoChamber.h"

#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

ACloneSpawner::ACloneSpawner()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ACloneSpawner::BeginPlay()
{
	Super::BeginPlay();
	CachedPlayer = FindPlayer();
}

void ACloneSpawner::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsActive) return;

	// Check if player's InputRecorder has completed any cycles
	CheckForCompletedCycles();

	// Process pending spawns (with delay)
	ProcessPendingSpawns(DeltaTime);

	// Remove dead clones from tracking
	CleanupDeadClones();
}

// ==================== PUBLIC API ====================

void ACloneSpawner::StartSpawning()
{
	bIsActive = true;
	CachedPlayer = FindPlayer();

	if (CachedPlayer && CachedPlayer->GetInputRecorder())
	{
		CachedPlayer->GetInputRecorder()->StartRecording();
		UE_LOG(LogEchoChamber, Log, TEXT("CloneSpawner: Started. Recording player input."));
	}
	else
	{
		UE_LOG(LogEchoChamber, Warning, TEXT("CloneSpawner: Could not find player or InputRecorder!"));
	}
}

void ACloneSpawner::StopSpawning()
{
	bIsActive = false;

	if (CachedPlayer && CachedPlayer->GetInputRecorder())
	{
		CachedPlayer->GetInputRecorder()->StopRecording();
	}

	PendingSpawns.Empty();
	UE_LOG(LogEchoChamber, Log, TEXT("CloneSpawner: Stopped."));
}

void ACloneSpawner::DestroyAllClones()
{
	for (AEchoChamberClone* Clone : ActiveClones)
	{
		if (Clone && IsValid(Clone))
		{
			Clone->Destroy();
		}
	}
	ActiveClones.Empty();
	PendingSpawns.Empty();

	UE_LOG(LogEchoChamber, Log, TEXT("CloneSpawner: All clones destroyed."));
}

int32 ACloneSpawner::GetActiveCloneCount() const
{
	int32 Count = 0;
	for (const AEchoChamberClone* Clone : ActiveClones)
	{
		if (Clone && IsValid(Clone) && Clone->IsAlive())
		{
			Count++;
		}
	}
	return Count;
}

void ACloneSpawner::ResetSpawner()
{
	StopSpawning();
	DestroyAllClones();
	CurrentGeneration = 0;
	TotalClonesSpawned = 0;

	UE_LOG(LogEchoChamber, Log, TEXT("CloneSpawner: Reset complete."));
}

// ==================== INTERNAL ====================

void ACloneSpawner::CheckForCompletedCycles()
{
	if (!CachedPlayer) return;

	UInputRecorder* Recorder = CachedPlayer->GetInputRecorder();
	if (!Recorder) return;

	// Consume all available completed cycles
	FRecordedCycle Cycle;
	while (Recorder->ConsumeNextCycle(Cycle))
	{
		CurrentGeneration++;

		// Don't spawn if at max capacity
		if (GetActiveCloneCount() >= MaxActiveClones)
		{
			UE_LOG(LogEchoChamber, Warning, TEXT("CloneSpawner: At max clone capacity (%d). Skipping cycle."), MaxActiveClones);
			continue;
		}

		// Queue spawn with delay (for warning VFX)
		FPendingSpawn Pending;
		Pending.Cycle = Cycle;
		Pending.DelayRemaining = SpawnDelay;
		Pending.Generation = CurrentGeneration;
		PendingSpawns.Add(Pending);

		// Broadcast new cycle event
		OnNewCycleBegin.Broadcast(CurrentGeneration);

		UE_LOG(LogEchoChamber, Log, TEXT("CloneSpawner: Cycle %d completed. Clone queued (delay: %.1fs)"),
			CurrentGeneration, SpawnDelay);
	}
}

void ACloneSpawner::ProcessPendingSpawns(float DeltaTime)
{
	for (int32 i = PendingSpawns.Num() - 1; i >= 0; i--)
	{
		PendingSpawns[i].DelayRemaining -= DeltaTime;

		if (PendingSpawns[i].DelayRemaining <= 0.0f)
		{
			SpawnCloneFromCycle(PendingSpawns[i].Cycle, PendingSpawns[i].Generation);
			PendingSpawns.RemoveAt(i);
		}
	}
}

void ACloneSpawner::SpawnCloneFromCycle(const FRecordedCycle& Cycle, int32 Generation)
{
	if (!CloneClass) 
	{
		UE_LOG(LogEchoChamber, Error, TEXT("CloneSpawner: No CloneClass set! Cannot spawn."));
		return;
	}

	UWorld* World = GetWorld();
	if (!World) return;

	// Spawn at the recorded start position
	FVector SpawnLocation = Cycle.StartPosition;
	SpawnLocation.Z += SpawnZOffset;
	FRotator SpawnRotation = Cycle.StartRotation;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AEchoChamberClone* NewClone = World->SpawnActor<AEchoChamberClone>(
		CloneClass, SpawnLocation, SpawnRotation, SpawnParams);

	if (NewClone)
	{
		// Configure clone
		NewClone->SetGeneration(Generation);
		NewClone->InitializeWithCycle(Cycle);
		NewClone->StartReplay();

		// Track it
		ActiveClones.Add(NewClone);
		TotalClonesSpawned++;

		// Broadcast event
		OnCloneSpawned.Broadcast(NewClone);

		UE_LOG(LogEchoChamber, Log, TEXT("CloneSpawner: Spawned clone Gen%d. Speed: %.2fx. Total active: %d"),
			Generation, GetSpeedMultiplierForGeneration(Generation), GetActiveCloneCount());
	}
}

void ACloneSpawner::CleanupDeadClones()
{
	for (int32 i = ActiveClones.Num() - 1; i >= 0; i--)
	{
		if (!ActiveClones[i] || !IsValid(ActiveClones[i]) || !ActiveClones[i]->IsAlive())
		{
			if (ActiveClones[i] && IsValid(ActiveClones[i]))
			{
				OnCloneDestroyed.Broadcast(ActiveClones[i]);
			}
			ActiveClones.RemoveAt(i);
		}
	}
}

float ACloneSpawner::GetSpeedMultiplierForGeneration(int32 Gen) const
{
	float Multiplier = 1.0f + (Gen * SpeedEscalationPerGen);
	return FMath::Min(Multiplier, MaxSpeedMultiplier);
}

AEchoChamberPlayerCharacter* ACloneSpawner::FindPlayer() const
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (PC)
	{
		return Cast<AEchoChamberPlayerCharacter>(PC->GetPawn());
	}
	return nullptr;
}
