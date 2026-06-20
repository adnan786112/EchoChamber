// Copyright 2024 Echo Chamber. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EchoChamberGameMode.generated.h"

class ACloneSpawner;
class AEchoChamberPlayerCharacter;
class AEchoChamberClone;

/** Game state enum */
UENUM(BlueprintType)
enum class EEchoGameState : uint8
{
	WaitingToStart	UMETA(DisplayName = "Waiting To Start"),
	Playing			UMETA(DisplayName = "Playing"),
	GameOver		UMETA(DisplayName = "Game Over"),
	Paused			UMETA(DisplayName = "Paused")
};

/** Delegate for game state changes */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGameStateChanged, EEchoGameState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnScoreChanged, int32, NewScore);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHighScoreBeaten, int32, NewHighScore);

/**
 * AEchoChamberGameMode
 * 
 * Controls the game flow:
 * - Countdown to start
 * - Tracks survival time as score
 * - Tracks clone kills for bonus points
 * - Handles death → game over → restart
 * - Persists high score within session
 * 
 * Set this as the GameMode in your level's World Settings.
 */
UCLASS()
class ECHOCHAMBER_API AEchoChamberGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AEchoChamberGameMode();

	virtual void Tick(float DeltaTime) override;
	virtual void StartPlay() override;

	// ==================== PUBLIC API ====================

	/** Start the game (call after countdown or immediately) */
	UFUNCTION(BlueprintCallable, Category = "Echo|Game")
	void StartGame();

	/** End the game (player died) */
	UFUNCTION(BlueprintCallable, Category = "Echo|Game")
	void EndGame();

	/** Restart the game */
	UFUNCTION(BlueprintCallable, Category = "Echo|Game")
	void RestartGame();

	/** Get current game state */
	UFUNCTION(BlueprintCallable, Category = "Echo|Game")
	EEchoGameState GetCurrentGameState() const { return CurrentGameState; }

	/** Get survival time in seconds */
	UFUNCTION(BlueprintCallable, Category = "Echo|Game")
	float GetSurvivalTime() const { return SurvivalTime; }

	/** Get total score (survival time + kill bonuses) */
	UFUNCTION(BlueprintCallable, Category = "Echo|Game")
	int32 GetScore() const { return CurrentScore; }

	/** Get high score for this session */
	UFUNCTION(BlueprintCallable, Category = "Echo|Game")
	int32 GetHighScore() const { return HighScore; }

	/** Get number of clones killed */
	UFUNCTION(BlueprintCallable, Category = "Echo|Game")
	int32 GetClonesKilled() const { return ClonesKilled; }

	/** Get the clone spawner */
	UFUNCTION(BlueprintCallable, Category = "Echo|Game")
	ACloneSpawner* GetCloneSpawner() const { return CloneSpawner; }

	/** Called when a clone is killed (by CloneSpawner event) */
	UFUNCTION(BlueprintCallable, Category = "Echo|Game")
	void OnCloneKilled(AEchoChamberClone* KilledClone);

	/** Called when player takes damage */
	UFUNCTION(BlueprintCallable, Category = "Echo|Game")
	void OnPlayerDamaged();

	// ==================== EVENTS ====================

	UPROPERTY(BlueprintAssignable, Category = "Echo|Game")
	FOnGameStateChanged OnGameStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Echo|Game")
	FOnScoreChanged OnScoreChanged;

	UPROPERTY(BlueprintAssignable, Category = "Echo|Game")
	FOnHighScoreBeaten OnHighScoreBeaten;

protected:
	// ==================== SETTINGS ====================

	/** Points awarded per second survived */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Scoring")
	int32 PointsPerSecond = 10;

	/** Bonus points per clone killed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Scoring")
	int32 PointsPerKill = 50;

	/** Multiplier bonus per generation of clone killed (later clones worth more) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Scoring")
	int32 PointsPerGenerationBonus = 10;

	/** Delay before auto-starting after level loads */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Game")
	float AutoStartDelay = 2.0f;

	/** Delay before allowing restart after game over */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Game")
	float RestartCooldown = 1.5f;

	/** Clone spawner class (auto-spawned if not found in level) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Game")
	TSubclassOf<ACloneSpawner> CloneSpawnerClass;

private:
	// ==================== RUNTIME STATE ====================

	EEchoGameState CurrentGameState = EEchoGameState::WaitingToStart;
	float SurvivalTime = 0.0f;
	int32 CurrentScore = 0;
	int32 HighScore = 0;
	int32 ClonesKilled = 0;
	float StartTimer = 0.0f;
	float GameOverTimer = 0.0f;
	bool bCanRestart = false;

	UPROPERTY()
	ACloneSpawner* CloneSpawner;

	UPROPERTY()
	AEchoChamberPlayerCharacter* CachedPlayer;

	// ==================== INTERNAL ====================

	void SetGameState(EEchoGameState NewState);
	void UpdateScore();
	void FindOrSpawnCloneSpawner();
	AEchoChamberPlayerCharacter* FindPlayer() const;
	void BindCloneSpawnerEvents();
};
