#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DreamProjectile.generated.h"

class USphereComponent;
class UProjectileMovementComponent;
class UStaticMeshComponent;

/** Proyectil de las armas mágicas (pistola de dedos, páginas del libro...). */
UCLASS(Blueprintable)
class DREAMING_API ADreamProjectile : public AActor
{
	GENERATED_BODY()

public:
	ADreamProjectile();

	/** Lo rellena el arma al disparar. */
	void InitHit(float InDamage, float InPoiseDamage, float InKnockback);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UProjectileMovementComponent> Movement;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile")
	float Damage = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile")
	float PoiseDamage = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile")
	float Knockback = 0.f;

	/** Evento para efectos (partículas, sonido) al impactar. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Projectile")
	void OnImpact(const FVector& Location);

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		FVector NormalImpulse, const FHitResult& Hit);
};
