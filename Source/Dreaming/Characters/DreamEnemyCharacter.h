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

	/** Si Kroker se aleja más que esto de su sitio inicial, deja de perseguirlo y vuelve (0 = sin límite). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI")
	float LeashDistance = 0.f;

	/** Zona rectangular (centro y semiejes en XY) fuera de la cual deja de perseguir. Si tiene tamaño, manda sobre LeashDistance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI")
	FVector LeashCenter = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI")
	FVector2D LeashExtent = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI")
	float AttackRange = 80.f;

	/** Pausa entre ataques. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI")
	float AttackCooldown = 1.6f;

	/** Probabilidad de que el ataque sea pesado. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI", meta = (ClampMin = 0, ClampMax = 1))
	float HeavyAttackChance = 0.25f;

	/** Distancia (borde a borde) a la que espera rodeando al jugador mientras no le toca atacar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI")
	float StandoffDistance = 170.f;

	/** Grados por segundo que gira para encarar al jugador. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI")
	float TurnRate = 420.f;

	/** Grados por segundo que corrige la dirección durante la carga del ataque (antes del golpe). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI")
	float AttackTrackingRate = 200.f;

	/** Embestida: ataque pesado desde más lejos, avanzando LungeDistance durante la carga (0 = no embiste). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI", meta = (ClampMin = 0))
	float LungeDistance = 0.f;

	/** Probabilidad de embestir cuando el jugador está a distancia de embestida. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI", meta = (ClampMin = 0, ClampMax = 1))
	float LungeChance = 0.4f;

	/** Cuántos enemigos pueden estar atacando a la vez. El resto espera rodeando. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI", meta = (ClampMin = 1))
	int32 MaxSimultaneousAttackers = 2;

	/** Segundos que reacciona tarde al ver al jugador por primera vez. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI", meta = (ClampMin = 0))
	float AggroReactionTime = 0.45f;

	/** Desactívalo si vas a usar Behavior Trees / StateTree en su lugar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI")
	bool bUseSimpleAI = true;

	/** Segundos que el cuerpo se queda en el suelo antes de desaparecer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Enemy")
	float CorpseDuration = 4.f;

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Enemy")
	virtual void ResetEnemy();

	/** Está peleando con el jugador (lo ha visto y no ha perdido su rastro). */
	UFUNCTION(BlueprintPure, Category = "Dreaming|AI")
	bool IsInCombat() const { return bEngaged && !bDefeated && !IsDead(); }

	/** Congela su IA (escenas del gato, cinemáticas). Corta el ataque que estuviera haciendo. */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|AI")
	void SetAIPaused(bool bPaused);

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

protected:
	// --- Piezas de la IA que reutilizan los enemigos con patrones (AI/DreamPatternEnemy) ---

	virtual void TickSimpleAI(float DeltaSeconds);

	/** Apunta que este enemigo acaba de atacar: así el resto del grupo espera un poco antes de atacar. */
	void MarkGroupAttack();

	void FaceTowards(const FVector& Direction, float DeltaSeconds, float DegreesPerSecond);
	bool IsOutsideLeash(const FVector& PlayerLocation) const;
	bool IsHoleAt(const FVector& FootLocation) const;
	bool CanTakeAttackSlot() const;
	void SetStrafing(bool bStrafe);

	FTransform HomeTransform;
	float AttackCooldownLeft = 0.f;
	float StrafeTimeLeft = 0.f;
	float StrafeSign = 1.f;
	float AggroDelayLeft = -1.f;
	bool bEngaged = false;
	bool bAIPaused = false;
	bool bLunging = false;
	bool bPlanLunge = false;
	float LungeTime = 0.f;
	bool bDefeated = false;
	FTimerHandle CorpseTimer;
};
