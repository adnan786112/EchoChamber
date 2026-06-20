// Copyright 2024 Echo Chamber. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "EchoChamberGameMode.h"
#include "EchoChamberHUD.generated.h"

class AEchoChamberGameMode;
class ACloneSpawner;
class AEchoChamberPlayerCharacter;

/**
 * AEchoChamberHUD
 * 
 * Minimal, dark-themed HUD that displays:
 * - Survival timer (center-top)
 * - Score (top-right)
 * - Clone count (top-left)
 * - Health bar (bottom-center)
 * - Cycle progress bar (shows when next clone spawns)
 * - Game Over screen with stats and restart prompt
 * 
 * Visual style: Glitchy, monochrome with red accents.
 * Designed to be subclassed in Blueprint for full polish, but works standalone.
 */
UCLASS()
class ECHOCHAMBER_API AEchoChamberHUD : public AHUD
{
	GENERATED_BODY()

public:
	AEchoChamberHUD();

	virtual void DrawHUD() override;
	virtual void BeginPlay() override;

protected:
	// ==================== COLOR SCHEME ====================

	/** Primary text color (light grey, slightly ghostly) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|HUD|Colors")
	FLinearColor TextColor = FLinearColor(0.85f, 0.85f, 0.9f, 1.0f);

	/** Score/important highlight color (electric cyan) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|HUD|Colors")
	FLinearColor HighlightColor = FLinearColor(0.0f, 0.9f, 1.0f, 1.0f);

	/** Warning/danger color (deep red) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|HUD|Colors")
	FLinearColor DangerColor = FLinearColor(1.0f, 0.15f, 0.15f, 1.0f);

	/** Background overlay color for panels */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|HUD|Colors")
	FLinearColor PanelColor = FLinearColor(0.02f, 0.02f, 0.05f, 0.7f);

	/** Health bar color (shifts from cyan to red as health drops) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|HUD|Colors")
	FLinearColor HealthFullColor = FLinearColor(0.0f, 0.9f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|HUD|Colors")
	FLinearColor HealthLowColor = FLinearColor(1.0f, 0.1f, 0.1f, 1.0f);

	/** Cycle progress bar color */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|HUD|Colors")
	FLinearColor CycleBarColor = FLinearColor(0.6f, 0.0f, 0.8f, 0.8f);

	// ==================== LAYOUT SETTINGS ====================

	/** Margin from screen edges */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|HUD|Layout")
	float EdgeMargin = 30.0f;

	/** Health bar width (fraction of screen) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|HUD|Layout")
	float HealthBarWidthFraction = 0.25f;

	/** Health bar height in pixels */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|HUD|Layout")
	float HealthBarHeight = 12.0f;

	/** Cycle bar height */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|HUD|Layout")
	float CycleBarHeight = 4.0f;

private:
	// ==================== CACHED REFERENCES ====================

	UPROPERTY()
	AEchoChamberGameMode* GameMode;

	UPROPERTY()
	AEchoChamberPlayerCharacter* Player;

	UPROPERTY()
	ACloneSpawner* CloneSpawner;

	// ==================== DRAW METHODS ====================

	void DrawPlayingHUD();
	void DrawWaitingHUD();
	void DrawGameOverHUD();

	// Individual elements
	void DrawSurvivalTimer();
	void DrawScore();
	void DrawCloneCount();
	void DrawHealthBar();
	void DrawCycleProgressBar();
	void DrawWarningFlash();

	// Utilities
	FString FormatTime(float Seconds) const;
	void DrawTextCentered(const FString& Text, float X, float Y, FLinearColor Color, float Scale = 1.0f);
	void CacheReferences();

	// ==================== VISUAL EFFECTS STATE ====================

	float WarningFlashAlpha = 0.0f;
	float GlitchOffset = 0.0f;
	float GlitchTimer = 0.0f;
};
