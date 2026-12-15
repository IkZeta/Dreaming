#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Combat/DreamBuildTypes.h"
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

	/** Lo rellena el arma al disparar (todo el daño cuenta como mágico). */
	void InitHit(float InDamage, float InPoiseDamage, float InKnockback);

	/** Igual, con el daño ya repartido entre energía y magia (builds, ceras, pegatinas). */
	void InitTypedHit(const FDreamOutgoingHit& InHit);

	/** Ajusta velocidad (0 = la de la clase) y tamaño del proyectil recién lanzado, según el arma. */
	void ApplyWeaponShape(float Speed, float Scale);

	/** Golpe completo que lleva el proyectil. Damage es su daño total (para Blueprint y efectos). */
	UPROPERTY(BlueprintReadOnly, Category = "Projectile")
	FDreamOutgoingHit HitData;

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
