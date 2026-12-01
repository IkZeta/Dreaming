#include "Combat/DreamProjectile.h"

#include "Characters/DreamCharacterBase.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ADreamProjectile::ADreamProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(16.f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Collision->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Collision->SetGenerateOverlapEvents(true);
	Collision->SetNotifyRigidBodyCollision(true);
	RootComponent = Collision;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeScale3D(FVector(0.25f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		Mesh->SetStaticMesh(SphereMesh.Object);
	}

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->InitialSpeed = 2200.f;
	Movement->MaxSpeed = 2200.f;
	Movement->ProjectileGravityScale = 0.f;
	Movement->bRotationFollowsVelocity = true;

	InitialLifeSpan = 4.f;
}

void ADreamProjectile::InitHit(float InDamage, float InPoiseDamage, float InKnockback)
{
	Damage = InDamage;
	PoiseDamage = InPoiseDamage;
	Knockback = InKnockback;
}

void ADreamProjectile::BeginPlay()
{
	Super::BeginPlay();

	if (APawn* InstigatorPawn = GetInstigator())
	{
		Collision->IgnoreActorWhenMoving(InstigatorPawn, true);
	}
	Collision->OnComponentBeginOverlap.AddDynamic(this, &ADreamProjectile::HandleOverlap);
	Collision->OnComponentHit.AddDynamic(this, &ADreamProjectile::HandleHit);
}

void ADreamProjectile::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ADreamCharacterBase* Target = Cast<ADreamCharacterBase>(OtherActor);
	ADreamCharacterBase* Attacker = Cast<ADreamCharacterBase>(GetInstigator());
	if (!Target || Target == Attacker || (Attacker && !Attacker->IsHostileTo(Target)))
	{
		return;
	}

	FVector Direction = Movement->Velocity.GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = GetActorForwardVector().GetSafeNormal2D();
	}

	Target->ReceiveDreamHit(Damage, PoiseDamage, Direction, Knockback, Attacker);
	Target->ApplyHitStop(0.04f);
	if (Attacker)
	{
		Attacker->NotifyHitLanded(Target);
	}
	OnImpact(GetActorLocation());
	Destroy();
}

void ADreamProjectile::HandleHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	FVector NormalImpulse, const FHitResult& Hit)
{
	OnImpact(Hit.ImpactPoint);
	Destroy();
}
