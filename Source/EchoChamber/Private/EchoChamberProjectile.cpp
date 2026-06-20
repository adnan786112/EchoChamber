// Copyright 2024 Echo Chamber. All Rights Reserved.

#include "EchoChamberProjectile.h"
#include "EchoChamberPlayerCharacter.h"
#include "EchoChamberClone.h"
#include "EchoChamber.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

AEchoChamberProjectile::AEchoChamberProjectile()
{
	PrimaryActorTick.bCanEverTick = true;

	// ==================== COLLISION ====================
	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->InitSphereRadius(CollisionRadius);
	CollisionSphere->SetCollisionProfileName(TEXT("Projectile"));
	
	// Setup collision responses
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CollisionSphere->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	CollisionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	CollisionSphere->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	
	// Bind events
	CollisionSphere->OnComponentHit.AddDynamic(this, &AEchoChamberProjectile::OnHit);
	CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &AEchoChamberProjectile::OnOverlap);

	RootComponent = CollisionSphere;

	// ==================== VISUAL MESH ====================
	ProjectileMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ProjectileMesh"));
	ProjectileMesh->SetupAttachment(RootComponent);
	ProjectileMesh->SetRelativeScale3D(FVector(0.1f, 0.1f, 0.3f)); // Elongated bullet shape
	ProjectileMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ProjectileMesh->CastShadow = false;

	// ==================== PROJECTILE MOVEMENT ====================
	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->UpdatedComponent = CollisionSphere;
	ProjectileMovement->InitialSpeed = Speed;
	ProjectileMovement->MaxSpeed = Speed;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = false;
	ProjectileMovement->ProjectileGravityScale = 0.0f; // No gravity for top-down
	ProjectileMovement->Friction = 0.0f;

	// ==================== DEFAULTS ====================
	InitialLifeSpan = 0.0f; // We manage lifetime ourselves
}

void AEchoChamberProjectile::BeginPlay()
{
	Super::BeginPlay();

	LifetimeRemaining = Lifetime;

	// Configure speed (in case it was changed in editor)
	ProjectileMovement->InitialSpeed = Speed;
	ProjectileMovement->MaxSpeed = Speed;

	// Auto-detect owner type from instigator
	if (GetInstigator())
	{
		if (GetInstigator()->IsA<AEchoChamberPlayerCharacter>())
		{
			OwnerType = EProjectileOwnerType::Player;
		}
		else if (GetInstigator()->IsA<AEchoChamberClone>())
		{
			OwnerType = EProjectileOwnerType::Clone;
		}
	}

	// Update visuals based on owner
	UpdateVisualsByOwner();

	// Ignore the actor that spawned us
	if (GetOwner())
	{
		CollisionSphere->MoveIgnoreActors.Add(GetOwner());
	}
}

void AEchoChamberProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Lifetime management
	LifetimeRemaining -= DeltaTime;
	if (LifetimeRemaining <= 0.0f)
	{
		DestroyProjectile();
	}
}

// ==================== PUBLIC API ====================

void AEchoChamberProjectile::SetOwnerType(EProjectileOwnerType InOwnerType)
{
	OwnerType = InOwnerType;
	UpdateVisualsByOwner();
}

void AEchoChamberProjectile::SetDirection(const FVector& Direction)
{
	if (!Direction.IsNearlyZero())
	{
		ProjectileMovement->Velocity = Direction.GetSafeNormal() * Speed;
	}
}

// ==================== COLLISION HANDLERS ====================

void AEchoChamberProjectile::OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	// Hit a wall or static geometry
	if (OtherActor && OtherActor != GetOwner())
	{
		if (ShouldDamage(OtherActor))
		{
			ApplyDamageToTarget(OtherActor);
		}
	}

	if (bDestroyOnHit)
	{
		DestroyProjectile();
	}
}

void AEchoChamberProjectile::OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == GetOwner()) return;

	if (ShouldDamage(OtherActor))
	{
		ApplyDamageToTarget(OtherActor);

		if (bDestroyOnHit)
		{
			DestroyProjectile();
		}
	}
}

// ==================== INTERNAL ====================

bool AEchoChamberProjectile::ShouldDamage(AActor* Target) const
{
	if (!Target) return false;

	// Player projectiles damage clones
	if (OwnerType == EProjectileOwnerType::Player)
	{
		return Target->IsA<AEchoChamberClone>();
	}

	// Clone projectiles damage the player
	if (OwnerType == EProjectileOwnerType::Clone)
	{
		return Target->IsA<AEchoChamberPlayerCharacter>();
	}

	return false;
}

void AEchoChamberProjectile::ApplyDamageToTarget(AActor* Target)
{
	if (!Target) return;

	// Apply damage via our custom damage functions
	if (AEchoChamberClone* Clone = Cast<AEchoChamberClone>(Target))
	{
		Clone->TakeDamageCustom(Damage);
		UE_LOG(LogEchoChamber, Verbose, TEXT("Projectile hit clone for %.1f damage"), Damage);
	}
	else if (AEchoChamberPlayerCharacter* Player = Cast<AEchoChamberPlayerCharacter>(Target))
	{
		Player->TakeDamageCustom(Damage);
		UE_LOG(LogEchoChamber, Verbose, TEXT("Projectile hit player for %.1f damage"), Damage);
	}
}

void AEchoChamberProjectile::DestroyProjectile()
{
	// Could spawn hit VFX here (particle burst at impact point)
	// For now, just destroy
	Destroy();
}

void AEchoChamberProjectile::UpdateVisualsByOwner()
{
	if (!ProjectileMesh) return;

	// Create dynamic material instance and set color based on owner
	UMaterialInterface* BaseMaterial = ProjectileMesh->GetMaterial(0);
	if (BaseMaterial)
	{
		UMaterialInstanceDynamic* DynMat = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (DynMat)
		{
			FLinearColor Color = (OwnerType == EProjectileOwnerType::Player) ? PlayerProjectileColor : CloneProjectileColor;
			DynMat->SetVectorParameterValue(FName("EmissiveColor"), Color);
			DynMat->SetVectorParameterValue(FName("BaseColor"), Color);
			ProjectileMesh->SetMaterial(0, DynMat);
		}
	}
}
