#pragma once

#include "CoreMinimal.h"
#include "Characters/DreamCharacterBase.h"
#include "DreamEnemyCharacter.generated.h"

/**
 * Enemigo básico: persigue al jugador, ataca a corta distancia y da realidad
 * fragmentada al morir. Vuelve a su sitio al descansar en una lucecita o al reaparecer.
 *
 * Variante "acorazada" (bOnlyDefeatedByHoles): inmune al daño. Hay que romperle la
 * postura a golpes y empujarlo a un agujero del sueño para vencerlo.
 */
UCLASS(Blueprintable)
class DREAMING_API ADreamEnemyCharacter : public ADreamCharacterBase
{
	GENERATED_BODY()

public:
	ADreamEnemyCharacter();

	/** Nombre visible sobre la barra de vida (localizable). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Enemy")
	FText EnemyName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dreaming|Enemy", meta = (ClampMin = 0))
	int32 RealityReward = 120;

	/** Inmune al daño: solo se le vence tirándolo a un agujero. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dreaming|Enemy")
	bool bOnlyDefeatedByHoles = false;

	/** Jefes y enemigos únicos: no reaparecen una vez vencidos. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category = "Dreaming|Enemy")
	bool bRespawnsOnReset = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI")
	float AggroRange = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI")
	float AttackRange = 170.f;

	/** Pausa entre ataques. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI")
	float AttackCooldown = 1.6f;

	/** Probabilidad de que el ataque sea pesado. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI", meta = (ClampMin = 0, ClampMax = 1))
	float HeavyAttackChance = 0.25f;

	/** Desactívalo si vas a usar Behavior Trees / StateTree en su lugar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI")
	bool bUseSimpleAI = true;

	/** Segundos que el cuerpo se queda en el suelo antes de desaparecer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Enemy")
	float CorpseDuration = 4.f;

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Enemy")
	void ResetEnemy();

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnEnemyReset();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void HandleDeath(AActor* Killer, EDreamDeathCause Cause) override;

private:
	UFUNCTION()
	void HandleWorldReset();

	void HideCorpse();
	void TickSimpleAI(float DeltaSeconds);

	FTransform HomeTransform;
	float AttackCooldownLeft = 0.f;
	bool bDefeated = false;
	FTimerHandle CorpseTimer;
};
