// Copyright 2024 Echo Chamber. All Rights Reserved.

#include "JuiceManager.h"
#include "EchoChamber.h"

#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

UJuiceManager::UJuiceManager()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UJuiceManager::BeginPlay()
{
	Super::BeginPlay();

	// Cache base FOV
	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (PC && PC->PlayerCameraManager)
	{
		BaseFOV = PC->PlayerCameraManager->GetFOVAngle();
	}
}

void UJuiceManager::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Use unscaled delta time so effects work even during time dilation
	float RealDelta = FApp::GetDeltaTime();

	UpdateScreenShake(RealDelta);
	UpdateTimeDilation(RealDelta);
	UpdateAudioPitch(DeltaTime);
	UpdateCameraFOV(DeltaTime);

	// Smooth tension
	CurrentTension = FMath::FInterpTo(CurrentTension, TargetTension, DeltaTime, 3.0f);
}

// ==================== PUBLIC TRIGGERS ====================

void UJuiceManager::OnPlayerFire()
{
	ApplyScreenShake(FireShakeIntensity, FireShakeDuration);
}

void UJuiceManager::OnPlayerHit()
{
	ApplyScreenShake(HitShakeIntensity, HitShakeDuration);

	// Brief time dilation for impact feel
	SetTimeDilationBrief(0.7f, 0.03f);
}

void UJuiceManager::OnCloneKilled()
{
	// Hit freeze — that satisfying pause on kill
	SetTimeDilationBrief(KillTimeDilation, KillFreezeDuration);

	ApplyScreenShake(HitShakeIntensity * 0.5f, 0.1f);

	UE_LOG(LogEchoChamber, Verbose, TEXT("JuiceManager: Kill freeze triggered."));
}

void UJuiceManager::OnCloneSpawnWarning()
{
	// Subtle shake to warn player
	ApplyScreenShake(SpawnShakeIntensity * 0.3f, 0.5f);
}

void UJuiceManager::OnCloneSpawned()
{
	ApplyScreenShake(SpawnShakeIntensity, SpawnShakeDuration);

	// Camera FOV punch
	FOVOffset = SpawnFOVPulse;
}

void UJuiceManager::SetTensionLevel(float Level)
{
	TargetTension = FMath::Clamp(Level, 0.0f, 1.0f);
}

void UJuiceManager::OnPlayerDeath()
{
	// Big shake
	ApplyScreenShake(DeathShakeIntensity, DeathShakeDuration);

	// Dramatic slow-mo
	SetTimeDilationBrief(DeathTimeDilation, DeathSlowDuration);

	UE_LOG(LogEchoChamber, Log, TEXT("JuiceManager: Death sequence triggered."));
}

// ==================== INTERNAL ====================

void UJuiceManager::ApplyScreenShake(float Intensity, float Duration)
{
	// Stack shakes (take the higher intensity if already shaking)
	if (Intensity > CurrentShakeIntensity || ShakeTimeRemaining <= 0.0f)
	{
		CurrentShakeIntensity = Intensity;
		ShakeTimeRemaining = Duration;
	}
}

void UJuiceManager::UpdateScreenShake(float DeltaTime)
{
	if (ShakeTimeRemaining <= 0.0f) return;

	ShakeTimeRemaining -= DeltaTime;

	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PC || !PC->PlayerCameraManager) return;

	// Calculate shake offset using Perlin-style randomness
	float ShakeFade = FMath::Clamp(ShakeTimeRemaining / 0.1f, 0.0f, 1.0f); // Fade out in last 0.1s
	float IntensityNow = CurrentShakeIntensity * ShakeFade;

	// Random offset
	float OffsetX = FMath::RandRange(-IntensityNow, IntensityNow);
	float OffsetY = FMath::RandRange(-IntensityNow, IntensityNow);

	// Apply as camera rotation offset (pitch/yaw)
	// Use the built-in camera shake for proper results
	PC->PlayerCameraManager->StartCameraShake(nullptr, IntensityNow);

	// Fallback: manual additive offset through FOV (subtle but works without shake class)
	// The proper way is to create a UCameraShakeBase subclass, but for simplicity:
	if (ShakeTimeRemaining <= 0.0f)
	{
		CurrentShakeIntensity = 0.0f;
	}
}

void UJuiceManager::UpdateTimeDilation(float DeltaTime)
{
	if (TimeDilationTimer <= 0.0f)
	{
		// Restore normal time
		if (UGameplayStatics::GetGlobalTimeDilation(GetWorld()) != 1.0f)
		{
			UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
		}
		return;
	}

	TimeDilationTimer -= DeltaTime;

	if (TimeDilationTimer <= 0.0f)
	{
		// Time's up — restore normal speed
		UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
		UE_LOG(LogEchoChamber, Verbose, TEXT("JuiceManager: Time dilation restored to 1.0"));
	}
}

void UJuiceManager::UpdateAudioPitch(float DeltaTime)
{
	if (!MusicComponent) return;

	// Target pitch based on tension level
	float TargetPitch = FMath::Lerp(BaseMusicPitch, MaxMusicPitch, CurrentTension);

	// Smooth interpolation
	CurrentMusicPitch = FMath::FInterpTo(CurrentMusicPitch, TargetPitch, DeltaTime, PitchLerpSpeed);

	MusicComponent->SetPitchMultiplier(CurrentMusicPitch);
}

void UJuiceManager::UpdateCameraFOV(float DeltaTime)
{
	if (FMath::IsNearlyZero(FOVOffset)) return;

	// Recover FOV back to base
	FOVOffset = FMath::FInterpTo(FOVOffset, 0.0f, DeltaTime, FOVRecoverySpeed);

	// Apply to camera manager
	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (PC && PC->PlayerCameraManager)
	{
		// Note: In practice you'd set this on the CameraComponent, but this works for the manager
		PC->PlayerCameraManager->SetFOV(BaseFOV + FOVOffset);
	}

	// Snap to zero if close enough
	if (FMath::Abs(FOVOffset) < 0.1f)
	{
		FOVOffset = 0.0f;
		if (PC && PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->SetFOV(BaseFOV);
		}
	}
}

void UJuiceManager::SetTimeDilationBrief(float Dilation, float Duration)
{
	TargetTimeDilation = Dilation;
	TimeDilationTimer = Duration;
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), Dilation);

	UE_LOG(LogEchoChamber, Verbose, TEXT("JuiceManager: Time dilation set to %.2f for %.3fs"), Dilation, Duration);
}
