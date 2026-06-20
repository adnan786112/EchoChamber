// Copyright 2024 Echo Chamber. All Rights Reserved.

#include "EchoChamberGameMode.h"
#include "CloneSpawner.h"
#include "EchoChamberPlayerCharacter.h"
#include "EchoChamberClone.h"
#include "EchoChamber.h"

#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

AEchoChamberGameMode::AEchoChamberGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AEchoChamberGameMode::StartPlay()
{
	Super::StartPlay();

	CachedPlayer = FindPlayer();
	FindOrSpawnCloneSpawner();

	// Start countdown timer
	StartTimer = AutoStartDelay;
	SetGameState(EEchoGameState::WaitingToStart);

	UE_LOG(LogEchoChamber, Log, TEXT("GameMode: Level loaded. Auto-start in %.1fs"), AutoStartDelay);
}

void AEchoChamberGameMode::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	switch (CurrentGameState)
	{
		case EEchoGameState::WaitingToStart:
		{
			StartTimer -= DeltaTime;
			if (StartTimer <= 0.0f)
			{
				StartGame();
			}
			break;
		}

		case EEchoGameState::Playing:
		{
			// Update survival time
			SurvivalTime += DeltaTime;

			// Update score
			UpdateScore();

			// Check if player died
			if (CachedPlayer && !CachedPlayer->IsAlive())
			{
				EndGame();
			}
			break;
		}

		case EEchoGameState::GameOver:
		{
			GameOverTimer -= DeltaTime;
			if (GameOverTimer <= 0.0f)
			{
				bCanRestart = true;
			}
			break;
		}

		default:
			break;
	}
}

// ==================== PUBLIC API ====================

void AEchoChamberGameMode::StartGame()
{
	SetGameState(EEchoGameState::Playing);

	// Reset stats
	SurvivalTime = 0.0f;
	CurrentScore = 0;
	ClonesKilled = 0;
	bCanRestart = false;

	// Start recording and spawning
	if (CloneSpawner)
	{
		CloneSpawner->StartSpawning();
	}

	// Enable player input
	if (CachedPlayer)
	{
		if (APlayerController* PC = Cast<APlayerController>(CachedPlayer->GetController()))
		{
			CachedPlayer->EnableInput(PC);
		}
	}

	UE_LOG(LogEchoChamber, Log, TEXT("GameMode: GAME STARTED!"));
}

void AEchoChamberGameMode::EndGame()
{
	SetGameState(EEchoGameState::GameOver);

	// Stop spawning
	if (CloneSpawner)
	{
		CloneSpawner->StopSpawning();
	}

	// Final score calculation
	UpdateScore();

	// Check high score
	if (CurrentScore > HighScore)
	{
		HighScore = CurrentScore;
		OnHighScoreBeaten.Broadcast(HighScore);
		UE_LOG(LogEchoChamber, Log, TEXT("GameMode: NEW HIGH SCORE! %d"), HighScore);
	}

	// Start restart cooldown
	GameOverTimer = RestartCooldown;
	bCanRestart = false;

	UE_LOG(LogEchoChamber, Log, TEXT("GameMode: GAME OVER! Score: %d | Survived: %.1fs | Clones killed: %d"),
		CurrentScore, SurvivalTime, ClonesKilled);
}

void AEchoChamberGameMode::RestartGame()
{
	if (!bCanRestart && CurrentGameState == EEchoGameState::GameOver) return;

	UE_LOG(LogEchoChamber, Log, TEXT("GameMode: Restarting..."));

	// Reset clone spawner
	if (CloneSpawner)
	{
		CloneSpawner->ResetSpawner();
	}

	// Reset player (simplest: reload the level)
	UGameplayStatics::OpenLevel(GetWorld(), FName(*GetWorld()->GetName()), false);
}

void AEchoChamberGameMode::OnCloneKilled(AEchoChamberClone* KilledClone)
{
	if (CurrentGameState != EEchoGameState::Playing) return;
	if (!KilledClone) return;

	ClonesKilled++;

	// Award points based on generation
	int32 KillPoints = PointsPerKill + (KilledClone->GetGeneration() * PointsPerGenerationBonus);
	CurrentScore += KillPoints;

	OnScoreChanged.Broadcast(CurrentScore);

	UE_LOG(LogEchoChamber, Log, TEXT("GameMode: Clone Gen%d killed! +%d points. Total kills: %d"),
		KilledClone->GetGeneration(), KillPoints, ClonesKilled);
}

void AEchoChamberGameMode::OnPlayerDamaged()
{
	// Hook for screen shake / VFX triggers
	// JuiceManager listens to this
}

// ==================== INTERNAL ====================

void AEchoChamberGameMode::SetGameState(EEchoGameState NewState)
{
	if (CurrentGameState == NewState) return;

	EEchoGameState OldState = CurrentGameState;
	CurrentGameState = NewState;

	OnGameStateChanged.Broadcast(NewState);

	UE_LOG(LogEchoChamber, Log, TEXT("GameMode: State changed from %d to %d"),
		(int32)OldState, (int32)NewState);
}

void AEchoChamberGameMode::UpdateScore()
{
	int32 NewScore = FMath::FloorToInt(SurvivalTime) * PointsPerSecond;
	NewScore += ClonesKilled * PointsPerKill;

	if (NewScore != CurrentScore)
	{
		CurrentScore = NewScore;
		OnScoreChanged.Broadcast(CurrentScore);
	}
}

void AEchoChamberGameMode::FindOrSpawnCloneSpawner()
{
	// First try to find one in the level
	TArray<AActor*> FoundSpawners;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ACloneSpawner::StaticClass(), FoundSpawners);

	if (FoundSpawners.Num() > 0)
	{
		CloneSpawner = Cast<ACloneSpawner>(FoundSpawners[0]);
		UE_LOG(LogEchoChamber, Log, TEXT("GameMode: Found existing CloneSpawner in level."));
	}
	else if (CloneSpawnerClass)
	{
		// Spawn one
		FActorSpawnParameters SpawnParams;
		CloneSpawner = GetWorld()->SpawnActor<ACloneSpawner>(CloneSpawnerClass, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
		UE_LOG(LogEchoChamber, Log, TEXT("GameMode: Spawned CloneSpawner."));
	}
	else
	{
		// Spawn default
		FActorSpawnParameters SpawnParams;
		CloneSpawner = GetWorld()->SpawnActor<ACloneSpawner>(ACloneSpawner::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
		UE_LOG(LogEchoChamber, Log, TEXT("GameMode: Spawned default CloneSpawner."));
	}

	if (CloneSpawner)
	{
		BindCloneSpawnerEvents();
	}
}

void AEchoChamberGameMode::BindCloneSpawnerEvents()
{
	if (!CloneSpawner) return;

	// Listen for clone deaths to award points
	CloneSpawner->OnCloneDestroyed.AddDynamic(this, &AEchoChamberGameMode::OnCloneKilled);
}

AEchoChamberPlayerCharacter* AEchoChamberGameMode::FindPlayer() const
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (PC)
	{
		return Cast<AEchoChamberPlayerCharacter>(PC->GetPawn());
	}
	return nullptr;
}
