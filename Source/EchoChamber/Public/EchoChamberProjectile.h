// Copyright 2024 Echo Chamber. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EchoChamberProjectile.generated.h"

class USphereComponent;
class UProjectileMovementComponent;
class UStaticMeshComponent;
class UNiagaraComponent;

/**
 * Enum to differentiate projectile ownership
 */
UENUM(BlueprintType)
enum class EProjectileOwnerType : uint8
{
	Player		UMETA(DisplayName = "Player"),
	Clone		UMETA(DisplayName = "Clone")
};

/**
 * AEchoChamberProjectile
 * 
 * Fast-moving projectile used by both the player and clones.
 * - Player projectiles damage clones
 * - Clone projectiles damage the player
 * - Projectiles ignore their owner type (no friendly fire)
 * 
 * Visual: Small, bright tracer with a short trail.
 * Player bullets = cyan. Clone bullets = red/purple.
 */
UCLASS()
class ECHOCHAMBER_API AEchoChamberProjectile : public AActor
{
	GENERATED_BODY()

public:
	AEchoChamberProjectile();

	virtual void Tick(float DeltaTime) override;

	// ==================== PUBLIC API ====================

	/** Set who owns this projectile (determines what it can damage) */
	UFUNCTION(BlueprintCallable, Category = "Echo|Projectile")
	void SetOwnerType(EProjectileOwnerType InOwnerType);

	/** Get owner type */
	UFUNCTION(BlueprintCallable, Category = "Echo|Projectile")
	EProjectileOwnerType GetOwnerType() const { return OwnerType; }

	/** Set the movement direction (call immediately after spawn) */
	UFUNCTION(BlueprintCallable, Category = "Echo|Projectile")
	void SetDirection(const FVector& Direction);

protected:
	virtual void BeginPlay() override;

private:
	// ==================== COMPONENTS ====================

	/** Collision sphere */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Echo|Projectile", meta = (AllowPrivateAccess = "true"))
	USphereComponent* CollisionSphere;

	/** Visual mesh (small sphere or stretched capsule for bullet shape) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Echo|Projectile", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* ProjectileMesh;

	/** Projectile movement component (handles velocity, homing, bounce) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Echo|Projectile", meta = (AllowPrivateAccess = "true"))
	UProjectileMovementComponent* ProjectileMovement;

	// ==================== SETTINGS ====================

	/** Projectile speed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Projectile", meta = (AllowPrivateAccess = "true"))
	float Speed = 3000.0f;

	/** Damage dealt on hit */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Projectile", meta = (AllowPrivateAccess = "true"))
	float Damage = 10.0f;

	/** Lifetime before auto-destroy (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Projectile", meta = (AllowPrivateAccess = "true"))
	float Lifetime = 3.0f;

	/** Collision radius */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Projectile", meta = (AllowPrivateAccess = "true"))
	float CollisionRadius = 8.0f;

	/** Whether this projectile is destroyed on hit or pierces */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Projectile", meta = (AllowPrivateAccess = "true"))
	bool bDestroyOnHit = true;

	/** Player projectile color (cyan) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Projectile|Visual", meta = (AllowPrivateAccess = "true"))
	FLinearColor PlayerProjectileColor = FLinearColor(0.0f, 0.9f, 1.0f, 1.0f);

	/** Clone projectile color (red/purple) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Echo|Projectile|Visual", meta = (AllowPrivateAccess = "true"))
	FLinearColor CloneProjectileColor = FLinearColor(1.0f, 0.1f, 0.3f, 1.0f);

	// ==================== RUNTIME STATE ====================

	EProjectileOwnerType OwnerType = EProjectileOwnerType::Player;
	float LifetimeRemaining = 0.0f;

	// ==================== INTERNAL ====================

	/** Called when projectile hits something */
	UFUNCTION()
	void OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	/** Called when projectile overlaps something */
	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void ApplyDamageToTarget(AActor* Target);
	void DestroyProjectile();
	void UpdateVisualsByOwner();
	bool ShouldDamage(AActor* Target) const;
};
