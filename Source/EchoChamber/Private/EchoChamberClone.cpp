// Copyright 2024 Echo Chamber. All Rights Reserved.

#include "EchoChamberClone.h"
#include "EchoChamberPlayerCharacter.h"
#include "EchoChamber.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

AEchoChamberClone::AEchoChamberClone()
{
	PrimaryActorTick.bCanEverTick = true;

	// Setup movement
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->MaxWalkSpeed = 600.0f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.0f;

	// Setup collision for overlap detection with player
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	GetCapsuleComponent()->OnComponentBeginOverlap.AddDynamic(this, &AEchoChamberClone::OnOverlapBegin);

	// Tag for identification
	Tags.Add(FName("EchoClone"));
}

void AEchoChamberClone::BeginPlay()
{
	Super::BeginPlay();
	CurrentHealth = MaxHealth;
}

void AEchoChamberClone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!IsAlive()) return;

	if (bIsReplaying)
	{
		ProcessReplay(DeltaTime);
	}

	// Decrease fire cooldown
	if (FireCooldown > 0.0f)
	{
		FireCooldown -= DeltaTime;
	}
}

// ==================== PUBLIC API ====================

void AEchoChamberClone::InitializeWithCycle(const FRecordedCycle& Cycle)
{
	RecordedCycle = Cycle;

	// Position clone at the start of the recorded path
	SetActorLocation(Cycle.StartPosition);
	SetActorRotation(Cycle.StartRotation);

	// Apply speed multiplier
	GetCharacterMovement()->MaxWalkSpeed = 600.0f * SpeedMultiplier;

	UE_LOG(LogEchoChamber, Log, TEXT("Clone initialized. Generation: %d, Snapshots: %d, Duration: %.2fs"),
		Generation, Cycle.Snapshots.Num(), Cycle.Duration);
}

void AEchoChamberClone::StartReplay()
{
	if (RecordedCycle.Snapshots.Num() == 0) return;

	bIsReplaying = true;
	CurrentPlaybackTime = 0.0f;
	CurrentSnapshotIndex = 0;

	UE_LOG(LogEchoChamber, Log, TEXT("Clone Gen%d starting replay."), Generation);
}

void AEchoChamberClone::StopReplay()
{
	bIsReplaying = false;
}

void AEchoChamberClone::TakeDamageCustom(float DamageAmount)
{
	if (!IsAlive()) return;

	CurrentHealth = FMath::Clamp(CurrentHealth - DamageAmount, 0.0f, MaxHealth);

	// Visual feedback: brief flash (handled by material parameter in Blueprint)
	// We just set the flag here

	if (CurrentHealth <= 0.0f)
	{
		OnCloneDeath();
	}
}

// ==================== INTERNAL ====================

void AEchoChamberClone::ProcessReplay(float DeltaTime)
{
	CurrentPlaybackTime += DeltaTime * SpeedMultiplier;

	// Check if we've exceeded the recording duration
	if (CurrentPlaybackTime >= RecordedCycle.Duration)
	{
		if (bLoopReplay)
		{
			// Loop back to start
			CurrentPlaybackTime = FMath::Fmod(CurrentPlaybackTime, RecordedCycle.Duration);
			CurrentSnapshotIndex = 0;

			// Teleport back to start position
			SetActorLocation(RecordedCycle.StartPosition);
			SetActorRotation(RecordedCycle.StartRotation);
		}
		else
		{
			StopReplay();
			return;
		}
	}

	// Get interpolated snapshot for current time
	FInputSnapshot CurrentSnapshot = InterpolateSnapshot(CurrentPlaybackTime);
	ApplySnapshot(CurrentSnapshot, DeltaTime);
}

FInputSnapshot AEchoChamberClone::InterpolateSnapshot(float Time) const
{
	const TArray<FInputSnapshot>& Snapshots = RecordedCycle.Snapshots;

	if (Snapshots.Num() == 0) return FInputSnapshot();
	if (Snapshots.Num() == 1) return Snapshots[0];

	// Find the two snapshots to interpolate between
	int32 IndexA = 0;
	int32 IndexB = 0;

	for (int32 i = 0; i < Snapshots.Num() - 1; i++)
	{
		if (Snapshots[i + 1].Timestamp >= Time)
		{
			IndexA = i;
			IndexB = i + 1;
			break;
		}
		IndexA = i;
		IndexB = FMath::Min(i + 1, Snapshots.Num() - 1);
	}

	// Calculate interpolation alpha
	float TimeA = Snapshots[IndexA].Timestamp;
	float TimeB = Snapshots[IndexB].Timestamp;
	float Alpha = (TimeB - TimeA > KINDA_SMALL_NUMBER) ? 
		FMath::Clamp((Time - TimeA) / (TimeB - TimeA), 0.0f, 1.0f) : 0.0f;

	// Interpolate
	FInputSnapshot Result;
	Result.Timestamp = Time;
	Result.MoveInput = FMath::Lerp(Snapshots[IndexA].MoveInput, Snapshots[IndexB].MoveInput, Alpha);
	Result.AimDirection = FMath::Lerp(Snapshots[IndexA].AimDirection, Snapshots[IndexB].AimDirection, Alpha).GetSafeNormal();
	Result.WorldPosition = FMath::Lerp(Snapshots[IndexA].WorldPosition, Snapshots[IndexB].WorldPosition, Alpha);
	Result.WorldRotation = FMath::Lerp(Snapshots[IndexA].WorldRotation, Snapshots[IndexB].WorldRotation, Alpha);
	Result.bIsFiring = Snapshots[IndexA].bIsFiring; // Don't interpolate booleans

	return Result;
}

void AEchoChamberClone::ApplySnapshot(const FInputSnapshot& Snapshot, float DeltaTime)
{
	// Move using recorded input (same logic as player)
	if (!Snapshot.MoveInput.IsNearlyZero())
	{
		const FVector MoveDirection = FVector(Snapshot.MoveInput.Y, Snapshot.MoveInput.X, 0.0f).GetSafeNormal();
		AddMovementInput(MoveDirection, 1.0f);
	}

	// Rotate to face aim direction
	if (!Snapshot.AimDirection.IsNearlyZero())
	{
		FRotator TargetRotation = Snapshot.AimDirection.Rotation();
		TargetRotation.Pitch = 0.0f;
		TargetRotation.Roll = 0.0f;
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), TargetRotation, DeltaTime, 15.0f));
	}

	// Fire if the player was firing at this point in time
	if (Snapshot.bIsFiring && FireCooldown <= 0.0f)
	{
		FireProjectile(Snapshot.AimDirection);
		FireCooldown = 1.0f / FireRate;
	}
}

void AEchoChamberClone::FireProjectile(const FVector& Direction)
{
	if (!CloneProjectileClass) return;

	UWorld* World = GetWorld();
	if (!World) return;

	FVector SpawnLocation = GetActorLocation() + (Direction * MuzzleOffset);
	SpawnLocation.Z = GetActorLocation().Z;
	FRotator SpawnRotation = Direction.Rotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	World->SpawnActor<AActor>(CloneProjectileClass, SpawnLocation, SpawnRotation, SpawnParams);
}

void AEchoChamberClone::OnCloneDeath()
{
	UE_LOG(LogEchoChamber, Log, TEXT("Clone Gen%d destroyed!"), Generation);

	StopReplay();

	// Broadcast event for score/VFX (GameMode listens)
	// For now, just destroy after a brief delay (allows death VFX to play)
	SetLifeSpan(0.5f);

	// Disable collision immediately
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetVisibility(false);
}

void AEchoChamberClone::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Deal contact damage to player
	if (AEchoChamberPlayerCharacter* Player = Cast<AEchoChamberPlayerCharacter>(OtherActor))
	{
		Player->TakeDamageCustom(ContactDamage);
	}
}
