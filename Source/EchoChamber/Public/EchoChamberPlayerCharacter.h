// Copyright 2024 Echo Chamber. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "EchoChamberPlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;
class UInputRecorder;

/**
 * EchoChamberPlayerCharacter
 * 
 * Top-down character with follow camera, full-auto weapon, and WASD/Arrow key movement.
 * The camera follows the player with a slight lag for juicy feel.
 * Visual tone: dark, glitchy, echo-chamber aesthetic.
 */
UCLASS()
class ECHOCHAMBER_API AEchoChamberPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AEchoChamberPlayerCharacter();

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	/** Get current health as a ratio (0-1) */
	UFUNCTION(BlueprintCallable, Category = "Echo|Health")
	float GetHealthPercent() const;

	/** Apply damage to the player */
	UFUNCTION(BlueprintCallable, Category = "Echo|Health")
	void TakeDamageCustom(float DamageAmount);

	/** Check if player is alive */
	UFUNCTION(BlueprintCallable, Category = "Echo|Health")
	bool IsAlive() const;

	/** Get the input recorder component */
	UFUNCTION(BlueprintCallable, Category = "Echo|Input")
	UInputRecorder* GetInputRecorder() const { return InputRecorder; }

protected:
	virtual void BeginPlay() override;

private:
	// ==================== COMPONENTS ====================

	/** Spring arm for follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Top-down follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

	/** Input recorder component - records all input for clone replay */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Echo|Input", meta = (AllowPrivateAccess = "true"))
	UInputRecorder* InputRecorder;

	// ==================== INPUT ACTIONS (Enhanced Input) ====================

	/** Input Mapping Context */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	UInputMappingContext* DefaultMappingContext;

	/** Move Input Action (WASD + Arrow Keys) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	UInputAction* MoveAction;

	/** Look/Aim Input Action (Mouse) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	UInputAction* LookAction;

	/** Fire Input Action (Left Mouse Button - Full Auto) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	UInputAction* FireAction;

	// ==================== CAMERA SETTINGS ====================

	/** Height of camera above player */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	float CameraHeight = 1200.0f;

	/** Camera lag speed (lower = more lag, juicier feel) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	float CameraLagSpeed = 8.0f;

	/** Camera rotation lag speed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	float CameraRotationLagSpeed = 12.0f;

	// ==================== MOVEMENT SETTINGS ====================

	/** Base movement speed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (AllowPrivateAccess = "true"))
	float MoveSpeed = 600.0f;

	// ==================== COMBAT SETTINGS ====================

	/** Projectile class to spawn */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<AActor> ProjectileClass;

	/** Fire rate (shots per second) for full-auto */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	float FireRate = 10.0f;

	/** Muzzle offset from character center */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	float MuzzleOffset = 50.0f;

	/** Maximum health */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	float MaxHealth = 100.0f;

	// ==================== RUNTIME STATE ====================

	float CurrentHealth;
	bool bIsFiring = false;
	float FireCooldown = 0.0f;
	FVector2D CurrentMoveInput;
	FVector AimDirection;

	// ==================== INPUT HANDLERS ====================

	void OnMove(const FInputActionValue& Value);
	void OnMoveStopped(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void OnFireStarted(const FInputActionValue& Value);
	void OnFireStopped(const FInputActionValue& Value);

	// ==================== INTERNAL ====================

	void HandleMovement(float DeltaTime);
	void HandleFiring(float DeltaTime);
	void FireProjectile();
	void UpdateAimDirection();
	void OnDeath();

public:
	/** Getters for components */
	FORCEINLINE USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	FORCEINLINE UCameraComponent* GetFollowCamera() const { return FollowCamera; }

	/** Get current aim direction (normalized) */
	UFUNCTION(BlueprintCallable, Category = "Echo|Combat")
	FVector GetAimDirection() const { return AimDirection; }

	/** Get whether player is currently firing */
	UFUNCTION(BlueprintCallable, Category = "Echo|Combat")
	bool IsFiring() const { return bIsFiring; }

	/** Get current movement input */
	UFUNCTION(BlueprintCallable, Category = "Echo|Movement")
	FVector2D GetCurrentMoveInput() const { return CurrentMoveInput; }
};
