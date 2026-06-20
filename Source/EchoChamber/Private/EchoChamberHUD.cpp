// Copyright 2024 Echo Chamber. All Rights Reserved.

#include "EchoChamberHUD.h"
#include "EchoChamberGameMode.h"
#include "EchoChamberPlayerCharacter.h"
#include "CloneSpawner.h"
#include "InputRecorder.h"
#include "EchoChamber.h"

#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"

AEchoChamberHUD::AEchoChamberHUD()
{
}

void AEchoChamberHUD::BeginPlay()
{
	Super::BeginPlay();
	CacheReferences();
}

void AEchoChamberHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas) return;

	// Lazy-cache references if not yet found
	if (!GameMode || !Player)
	{
		CacheReferences();
	}

	if (!GameMode) return;

	// Random glitch offset for that echo chamber aesthetic
	GlitchTimer += GetWorld()->GetDeltaSeconds();
	if (GlitchTimer > 0.1f)
	{
		GlitchTimer = 0.0f;
		GlitchOffset = FMath::RandRange(-2.0f, 2.0f);
	}

	switch (GameMode->GetCurrentGameState())
	{
		case EEchoGameState::WaitingToStart:
			DrawWaitingHUD();
			break;

		case EEchoGameState::Playing:
			DrawPlayingHUD();
			break;

		case EEchoGameState::GameOver:
			DrawGameOverHUD();
			break;

		default:
			break;
	}
}

// ==================== STATE-SPECIFIC DRAWS ====================

void AEchoChamberHUD::DrawWaitingHUD()
{
	float CenterX = Canvas->ClipX * 0.5f;
	float CenterY = Canvas->ClipY * 0.4f;

	// Game title
	DrawTextCentered(TEXT("ECHO CHAMBER"), CenterX, CenterY - 60.0f, HighlightColor, 2.5f);

	// Subtitle with glitch
	DrawTextCentered(TEXT("Your past hunts you."), CenterX + GlitchOffset, CenterY, TextColor, 1.2f);

	// Ready prompt
	DrawTextCentered(TEXT("GET READY..."), CenterX, CenterY + 80.0f, DangerColor, 1.5f);
}

void AEchoChamberHUD::DrawPlayingHUD()
{
	DrawSurvivalTimer();
	DrawScore();
	DrawCloneCount();
	DrawHealthBar();
	DrawCycleProgressBar();
	DrawWarningFlash();
}

void AEchoChamberHUD::DrawGameOverHUD()
{
	float CenterX = Canvas->ClipX * 0.5f;
	float CenterY = Canvas->ClipY * 0.35f;

	// Dark overlay
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f), 0, 0, Canvas->ClipX, Canvas->ClipY);

	// GAME OVER text with glitch
	DrawTextCentered(TEXT("ECHO TERMINATED"), CenterX + GlitchOffset, CenterY - 40.0f, DangerColor, 2.5f);
	// Double-render with offset for glitch effect
	DrawTextCentered(TEXT("ECHO TERMINATED"), CenterX - GlitchOffset * 0.5f, CenterY - 38.0f, 
		FLinearColor(DangerColor.R, DangerColor.G, DangerColor.B, 0.3f), 2.5f);

	// Stats
	float StatsY = CenterY + 40.0f;
	float LineHeight = 35.0f;

	if (GameMode)
	{
		FString TimeStr = FString::Printf(TEXT("SURVIVED: %s"), *FormatTime(GameMode->GetSurvivalTime()));
		DrawTextCentered(TimeStr, CenterX, StatsY, TextColor, 1.3f);

		FString ScoreStr = FString::Printf(TEXT("SCORE: %d"), GameMode->GetScore());
		DrawTextCentered(ScoreStr, CenterX, StatsY + LineHeight, HighlightColor, 1.5f);

		FString KillsStr = FString::Printf(TEXT("ECHOES SILENCED: %d"), GameMode->GetClonesKilled());
		DrawTextCentered(KillsStr, CenterX, StatsY + LineHeight * 2, TextColor, 1.1f);

		// High score
		if (GameMode->GetScore() >= GameMode->GetHighScore() && GameMode->GetHighScore() > 0)
		{
			DrawTextCentered(TEXT("** NEW HIGH SCORE **"), CenterX, StatsY + LineHeight * 3, HighlightColor, 1.2f);
		}

		// Restart prompt
		DrawTextCentered(TEXT("PRESS [R] TO ECHO AGAIN"), CenterX, StatsY + LineHeight * 4.5f, 
			FLinearColor(TextColor.R, TextColor.G, TextColor.B, 0.7f + FMath::Sin(GetWorld()->GetTimeSeconds() * 3.0f) * 0.3f), 1.0f);
	}
}

// ==================== INDIVIDUAL ELEMENTS ====================

void AEchoChamberHUD::DrawSurvivalTimer()
{
	if (!GameMode) return;

	float CenterX = Canvas->ClipX * 0.5f;
	float Y = EdgeMargin;

	FString TimeStr = FormatTime(GameMode->GetSurvivalTime());
	DrawTextCentered(TimeStr, CenterX, Y, TextColor, 1.8f);
}

void AEchoChamberHUD::DrawScore()
{
	if (!GameMode) return;

	float X = Canvas->ClipX - EdgeMargin - 100.0f;
	float Y = EdgeMargin;

	FString ScoreStr = FString::Printf(TEXT("%d"), GameMode->GetScore());

	// Panel background
	DrawRect(PanelColor, X - 10.0f, Y - 5.0f, 120.0f, 35.0f);

	DrawText(TEXT("SCORE"), HighlightColor, X, Y, nullptr, 0.8f);
	DrawText(ScoreStr, TextColor, X, Y + 15.0f, nullptr, 1.2f);
}

void AEchoChamberHUD::DrawCloneCount()
{
	if (!CloneSpawner) return;

	float X = EdgeMargin;
	float Y = EdgeMargin;

	int32 Count = CloneSpawner->GetActiveCloneCount();
	FString CountStr = FString::Printf(TEXT("%d"), Count);

	// Panel background
	DrawRect(PanelColor, X - 10.0f, Y - 5.0f, 130.0f, 35.0f);

	// Color shifts to red as clone count grows
	FLinearColor CountColor = FMath::Lerp(HighlightColor, DangerColor, FMath::Clamp(Count / 10.0f, 0.0f, 1.0f));

	DrawText(TEXT("ECHOES"), CountColor, X, Y, nullptr, 0.8f);
	DrawText(CountStr, CountColor, X, Y + 15.0f, nullptr, 1.5f);
}

void AEchoChamberHUD::DrawHealthBar()
{
	if (!Player) return;

	float BarWidth = Canvas->ClipX * HealthBarWidthFraction;
	float BarX = (Canvas->ClipX - BarWidth) * 0.5f;
	float BarY = Canvas->ClipY - EdgeMargin - HealthBarHeight;

	float HealthPercent = Player->GetHealthPercent();

	// Health color interpolation
	FLinearColor CurrentHealthColor = FMath::Lerp(HealthLowColor, HealthFullColor, HealthPercent);

	// Background
	DrawRect(PanelColor, BarX - 2.0f, BarY - 2.0f, BarWidth + 4.0f, HealthBarHeight + 4.0f);

	// Health fill
	DrawRect(CurrentHealthColor, BarX, BarY, BarWidth * HealthPercent, HealthBarHeight);

	// Border
	FLinearColor BorderColor = FLinearColor(CurrentHealthColor.R, CurrentHealthColor.G, CurrentHealthColor.B, 0.5f);
	// Top border
	DrawRect(BorderColor, BarX, BarY - 1.0f, BarWidth, 1.0f);
	// Bottom border
	DrawRect(BorderColor, BarX, BarY + HealthBarHeight, BarWidth, 1.0f);
	// Left border
	DrawRect(BorderColor, BarX - 1.0f, BarY, 1.0f, HealthBarHeight);
	// Right border
	DrawRect(BorderColor, BarX + BarWidth, BarY, 1.0f, HealthBarHeight);
}

void AEchoChamberHUD::DrawCycleProgressBar()
{
	if (!Player || !Player->GetInputRecorder()) return;

	UInputRecorder* Recorder = Player->GetInputRecorder();
	float Progress = Recorder->GetCurrentCycleProgress();

	// Full-width thin bar at very top of screen
	float BarWidth = Canvas->ClipX;
	float BarY = 0.0f;

	// Background
	DrawRect(FLinearColor(0.05f, 0.0f, 0.1f, 0.5f), 0, BarY, BarWidth, CycleBarHeight);

	// Progress fill (gets more intense as it nears completion)
	FLinearColor BarColor = FMath::Lerp(
		FLinearColor(CycleBarColor.R, CycleBarColor.G, CycleBarColor.B, 0.3f),
		CycleBarColor,
		Progress
	);
	DrawRect(BarColor, 0, BarY, BarWidth * Progress, CycleBarHeight);

	// Flash when near end (last 20%)
	if (Progress > 0.8f)
	{
		float FlashAlpha = FMath::Sin(GetWorld()->GetTimeSeconds() * 10.0f) * 0.3f + 0.3f;
		DrawRect(FLinearColor(DangerColor.R, DangerColor.G, DangerColor.B, FlashAlpha),
			0, BarY, BarWidth, CycleBarHeight);
	}
}

void AEchoChamberHUD::DrawWarningFlash()
{
	// Fade out any active warning flash (triggered when player takes damage)
	if (WarningFlashAlpha > 0.0f)
	{
		DrawRect(FLinearColor(DangerColor.R, DangerColor.G, DangerColor.B, WarningFlashAlpha * 0.15f),
			0, 0, Canvas->ClipX, Canvas->ClipY);
		WarningFlashAlpha -= GetWorld()->GetDeltaSeconds() * 3.0f;
	}
}

// ==================== UTILITIES ====================

FString AEchoChamberHUD::FormatTime(float Seconds) const
{
	int32 Minutes = FMath::FloorToInt(Seconds / 60.0f);
	int32 Secs = FMath::FloorToInt(FMath::Fmod(Seconds, 60.0f));
	int32 Hundredths = FMath::FloorToInt(FMath::Fmod(Seconds * 100.0f, 100.0f));

	return FString::Printf(TEXT("%02d:%02d.%02d"), Minutes, Secs, Hundredths);
}

void AEchoChamberHUD::DrawTextCentered(const FString& Text, float X, float Y, FLinearColor Color, float Scale)
{
	if (!Canvas) return;

	// UCanvas has no DefaultFont in UE5 - use the engine's built-in font
	UFont* Font = GEngine ? GEngine->GetLargeFont() : nullptr;
	if (!Font) return;

	float TextWidth = 0.0f;
	float TextHeight = 0.0f;

	// Estimate text size
	Canvas->TextSize(Font, Text, TextWidth, TextHeight, Scale, Scale);

	float DrawX = X - (TextWidth * 0.5f);
	float DrawY = Y;

	DrawText(Text, Color, DrawX, DrawY, Font, Scale);
}

void AEchoChamberHUD::CacheReferences()
{
	GameMode = Cast<AEchoChamberGameMode>(UGameplayStatics::GetGameMode(GetWorld()));

	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (PC)
	{
		Player = Cast<AEchoChamberPlayerCharacter>(PC->GetPawn());
	}

	if (GameMode)
	{
		CloneSpawner = GameMode->GetCloneSpawner();
	}
}
