// Copyright 2024 Echo Chamber. All Rights Reserved.

#include "EchoChamberPlayerCharacter.h"
#include "InputRecorder.h"
#include "EchoChamber.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Engine/World.h"

AEchoChamberPlayerCharacter::AEchoChamberPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// ==================== CHARACTER MOVEMENT SETUP ====================
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->MaxWalkSpeed = MoveSpeed;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.0f;
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// ==================== CAMERA BOOM (Spring Arm) ====================
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = CameraHeight;
	CameraBoom->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f)); // Top-down
	CameraBoom->bDoCollisionTest = false; // Don't clip through walls
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = CameraLagSpeed;
	CameraBoom->bEnableCameraRotationLag = true;
	CameraBoom->CameraRotationLagSpeed = CameraRotationLagSpeed;
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw = false;
	CameraBoom->bInheritRoll = false;

	// ==================== FOLLOW CAMERA ====================
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// ==================== INPUT RECORDER ====================
	InputRecorder = CreateDefaultSubobject<UInputRecorder>(TEXT("InputRecorder"));

	// ==================== DEFAULTS ====================
	CurrentHealth = MaxHealth;
	AimDirection = FVector::ForwardVector;
}

void AEchoChamberPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = MaxHealth;

	// Setup Enhanced Input
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = 
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}

		// Show mouse cursor for aiming
		PlayerController->bShowMouseCursor = true;
		PlayerController->DefaultMouseCursor = EMouseCursor::Crosshairs;
	}

	UE_LOG(LogEchoChamber, Log, TEXT("Player Character initialized. Health: %.0f, FireRate: %.1f"), MaxHealth, FireRate);
}

void AEchoChamberPlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!IsAlive()) return;

	HandleMovement(DeltaTime);
	UpdateAimDirection();
	HandleFiring(DeltaTime);

	// Update character rotation to face aim direction
	if (!AimDirection.IsNearlyZero())
	{
		FRotator TargetRotation = AimDirection.Rotation();
		TargetRotation.Pitch = 0.0f;
		TargetRotation.Roll = 0.0f;
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), TargetRotation, DeltaTime, 15.0f));
	}
}

void AEchoChamberPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Movement - WASD + Arrow Keys (both bound to the same action in Input Mapping Context)
		if (MoveAction)
		{
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AEchoChamberPlayerCharacter::OnMove);
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Completed, this, &AEchoChamberPlayerCharacter::OnMoveStopped);
		}

		// Look/Aim - Mouse position
		if (LookAction)
		{
			EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AEchoChamberPlayerCharacter::OnLook);
		}

		// Fire - Left Mouse Button (Full Auto: Started + Completed)
		if (FireAction)
		{
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &AEchoChamberPlayerCharacter::OnFireStarted);
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Completed, this, &AEchoChamberPlayerCharacter::OnFireStopped);
		}
	}
}

// ==================== INPUT HANDLERS ====================

void AEchoChamberPlayerCharacter::OnMove(const FInputActionValue& Value)
{
	CurrentMoveInput = Value.Get<FVector2D>();
}

void AEchoChamberPlayerCharacter::OnMoveStopped(const FInputActionValue& Value)
{
	CurrentMoveInput = FVector2D::ZeroVector;
}

void AEchoChamberPlayerCharacter::OnLook(const FInputActionValue& Value)
{
	// Mouse position is handled in UpdateAimDirection via cursor trace
}

void AEchoChamberPlayerCharacter::OnFireStarted(const FInputActionValue& Value)
{
	bIsFiring = true;
}

void AEchoChamberPlayerCharacter::OnFireStopped(const FInputActionValue& Value)
{
	bIsFiring = false;
}

// ==================== MOVEMENT ====================

void AEchoChamberPlayerCharacter::HandleMovement(float DeltaTime)
{
	if (CurrentMoveInput.IsNearlyZero()) return;

	// Convert 2D input to world-space movement direction
	// For top-down: X input = world Y, Y input = world X
	const FVector MoveDirection = FVector(CurrentMoveInput.Y, CurrentMoveInput.X, 0.0f).GetSafeNormal();

	// Apply movement
	AddMovementInput(MoveDirection, 1.0f);
}

// ==================== AIM ====================

void AEchoChamberPlayerCharacter::UpdateAimDirection()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) return;

	// Trace from mouse cursor to the ground plane
	FHitResult HitResult;
	PC->GetHitResultUnderCursor(ECollisionChannel::ECC_Visibility, false, HitResult);

	if (HitResult.bBlockingHit)
	{
		FVector Direction = HitResult.ImpactPoint - GetActorLocation();
		Direction.Z = 0.0f;

		if (!Direction.IsNearlyZero())
		{
			AimDirection = Direction.GetSafeNormal();
		}
	}
}

// ==================== COMBAT ====================

void AEchoChamberPlayerCharacter::HandleFiring(float DeltaTime)
{
	// Decrease cooldown
	if (FireCooldown > 0.0f)
	{
		FireCooldown -= DeltaTime;
	}

	// Full-auto: fire while button is held
	if (bIsFiring && FireCooldown <= 0.0f)
	{
		FireProjectile();
		FireCooldown = 1.0f / FireRate;
	}
}

void AEchoChamberPlayerCharacter::FireProjectile()
{
	if (!ProjectileClass) return;

	UWorld* World = GetWorld();
	if (!World) return;

	// Spawn position: character center + offset in aim direction
	FVector SpawnLocation = GetActorLocation() + (AimDirection * MuzzleOffset);
	SpawnLocation.Z = GetActorLocation().Z; // Keep on same plane

	FRotator SpawnRotation = AimDirection.Rotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = GetInstigator();
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	World->SpawnActor<AActor>(ProjectileClass, SpawnLocation, SpawnRotation, SpawnParams);
}

// ==================== HEALTH ====================

float AEchoChamberPlayerCharacter::GetHealthPercent() const
{
	return (MaxHealth > 0.0f) ? (CurrentHealth / MaxHealth) : 0.0f;
}

void AEchoChamberPlayerCharacter::TakeDamageCustom(float DamageAmount)
{
	if (!IsAlive()) return;

	CurrentHealth = FMath::Clamp(CurrentHealth - DamageAmount, 0.0f, MaxHealth);

	UE_LOG(LogEchoChamber, Log, TEXT("Player took %.1f damage. Health: %.1f/%.1f"), DamageAmount, CurrentHealth, MaxHealth);

	if (CurrentHealth <= 0.0f)
	{
		OnDeath();
	}
}

bool AEchoChamberPlayerCharacter::IsAlive() const
{
	return CurrentHealth > 0.0f;
}

void AEchoChamberPlayerCharacter::OnDeath()
{
	UE_LOG(LogEchoChamber, Log, TEXT("Player has died!"));

	// Disable input
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		DisableInput(PC);
	}

	// Notify GameMode
	// The GameMode will handle showing death screen and restart
}
