#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/DreamTypes.h"
#include "Combat/DreamBuildTypes.h"
#include "Animation/DreamAnimInstance.h"
#include "DreamCharacterBase.generated.h"

class UDreamAttributeComponent;
class UDreamWeaponData;
class UStaticMeshComponent;
class USkeletalMesh;
class ADreamHole;

/**
 * Base común del jugador y los enemigos: atributos, arma, ataques,
 * recibir golpes con empuje y caer por los agujeros del sueño.
 */
UCLASS(Abstract)
class DREAMING_API ADreamCharacterBase : public ACharacter
{
	GENERATED_BODY()

public:
	ADreamCharacterBase();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dreaming")
	TObjectPtr<UDreamAttributeComponent> Attributes;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dreaming")
	TObjectPtr<UStaticMeshComponent> WeaponMesh;

	/**
	 * Cuerpo provisional (cilindro + "nariz") para probar sin modelos.
	 * Se oculta solo en cuanto el personaje tiene una malla esquelética asignada.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dreaming|Placeholder")
	TObjectPtr<UStaticMeshComponent> PlaceholderBody;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dreaming|Placeholder")
	TObjectPtr<UStaticMeshComponent> PlaceholderNose;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Placeholder")
	FLinearColor PlaceholderColor = FLinearColor(0.8f, 0.8f, 0.9f);

	/**
	 * Modelo importado (p. ej. SK_Kroker). Si existe se pone en el Mesh al empezar, con la cápsula indicada,
	 * y se ocultan las formas provisionales. Si no está en el proyecto, se siguen usando las formas.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Model")
	TSoftObjectPtr<USkeletalMesh> ModelAsset;

	/** Modelo que se usa si ModelAsset no está en el proyecto (p. ej. el Kroker de Blender si falta el de Tripo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Model")
	TSoftObjectPtr<USkeletalMesh> FallbackModelAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Model")
	float ModelCapsuleRadius = 35.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Model")
	float ModelCapsuleHalfHeight = 78.f;

	/** Pone ModelAsset en el Mesh (pivote en los pies, mirando a +Y). Devuelve true si hay modelo. */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Model")
	bool ApplyModel();

	/**
	 * Velocidades (cm/s) a las que las animaciones de andar y correr no patinan, para una cápsula de 78 de
	 * media altura (Kroker). Se escalan solas con ModelCapsuleHalfHeight.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Model")
	float AnimWalkSpeed = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Model")
	float AnimRunSpeed = 330.f;

	/**
	 * Pone UDreamAnimInstance en la malla si no tiene ya un Anim Blueprint propio.
	 * Las animaciones se buscan por el nombre de la malla (ver UDreamAnimInstance).
	 */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Model")
	void SetupAnimation();

	/** La animación nativa del personaje, o nullptr si usa un Anim Blueprint propio o no tiene modelo. */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Model")
	UDreamAnimInstance* GetDreamAnim() const;

	/** Atajo: reproduce una acción en la animación nativa si la hay. */
	bool PlayDreamAnim(EDreamAnim Action, float Duration = -1.f, bool bLoop = false, bool bHold = false,
		bool bUpperBody = false, float BlendIn = 0.1f, float BlendOut = 0.15f, EDreamAnim NextLoop = EDreamAnim::None);

	/** Aplica PlaceholderColor al cuerpo provisional. */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Placeholder")
	void RefreshPlaceholderColor();

	// --- Armas -----------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Weapon")
	virtual void EquipWeapon(UDreamWeaponData* NewWeapon);

	UFUNCTION(BlueprintPure, Category = "Dreaming|Weapon")
	UDreamWeaponData* GetEquippedWeapon() const { return EquippedWeapon; }

	/** Daño a puño si no lleva arma. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Weapon")
	float UnarmedDamage = 40.f;

	/** Sin arma: segundos desde que empieza el ataque hasta que golpea (el aviso que ve el rival). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Weapon", meta = (ClampMin = 0.01))
	float UnarmedHitDelay = 0.2f;

	/** Sin arma: segundos que dura el ataque entero. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Weapon", meta = (ClampMin = 0.05))
	float UnarmedRecovery = 0.5f;

	/** Tipo del daño a puño o del ataque sin arma (un enemigo hecho de sueño podría pegar con magia). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Weapon")
	EDreamDamageType UnarmedDamageType = EDreamDamageType::Energy;

	/**
	 * Golpe que sale con el ataque ligero o pesado: daño de energía y mágico, postura y empuje.
	 * Por defecto: el arma equipada (+0, sin cera) o el puño. El jugador lo sobrescribe con su build.
	 */
	virtual FDreamOutgoingHit BuildAttackHit(bool bHeavy) const;

	/** Estamina y lucidez que cuesta el ataque (el jugador aplica Destreza y pegatinas). */
	virtual float GetAttackStaminaCost(bool bHeavy) const;
	virtual float GetAttackLucidityCost(bool bHeavy) const;

	/** Velocidad de ataque: 1 = normal, 1.1 = un 10 % más rápido (acorta el aviso y la recuperación). */
	virtual float GetAttackSpeedMultiplier() const { return 1.f; }

	/** Ataque ligero o pesado con el arma equipada. Devuelve false si no puede atacar ahora. */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Combat")
	virtual bool TryAttack(bool bHeavy);

	UFUNCTION(BlueprintPure, Category = "Dreaming|Combat")
	bool IsBusy() const { return bIsAttacking || bIsDodging || StunTimeLeft > 0.f; }

	/** Aturdido por un golpe (no puede atacar ni esquivar). */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Combat")
	bool IsStunned() const { return StunTimeLeft > 0.f; }

	/** Entre el inicio del ataque y el golpe: el momento en que aún se puede corregir la dirección. */
	bool IsAttackWindingUp() const;

	/** Corta el ataque en curso (sin golpe). */
	void InterruptAttack();

	/** Lo han desviado con un parry: hasta este momento, el siguiente golpe de frente es un contraataque crítico. */
	float RiposteOpenUntil = -1.f;

	/** Multiplicador del daño del contraataque tras un parry. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat", meta = (ClampMin = 1))
	float RiposteDamageMultiplier = 3.f;

	/** Corta su ataque y lo deja aturdido Duration segundos, con la animación de golpe. */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Combat")
	void ApplyStun(float Duration);

	/** Cualquier golpe recibido corta su ataque y lo deja aturdido FlinchDuration (enemigos pequeños). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat")
	bool bFlinchOnHit = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat", meta = (ClampMin = 0))
	float FlinchDuration = 0.4f;

	/** Aturdimiento al romperse la postura (además, la postura rota ya deja al enemigo sin atacar). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat", meta = (ClampMin = 0))
	float PoiseBreakStunDuration = 0.7f;

	/**
	 * Congela al personaje un instante al dar o recibir un golpe (hitstop), para que el impacto se note.
	 * Pausa también sus ataques para que el golpe siga sincronizado con la animación.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Combat")
	virtual void ApplyHitStop(float Duration);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Feel", meta = (ClampMin = 0))
	float HitStopLight = 0.055f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Feel", meta = (ClampMin = 0))
	float HitStopHeavy = 0.095f;

	// --- Recibir golpes y empujes ------------------------------------------

	/**
	 * Punto de entrada de todo golpe: hace daño, quita postura y empuja.
	 * El empuje se reduce con KnockbackResistance salvo que la postura esté rota.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Combat")
	virtual void ReceiveDreamHit(float Damage, float PoiseDamage, FVector Direction, float KnockbackForce, AActor* HitInstigator);

	/** Avisa de que un golpe nuestro ha alcanzado a Target (el jugador lo usa para cargar el especial). */
	virtual void NotifyHitLanded(ADreamCharacterBase* Target) {}

	/** Avisa de que acabamos de dar un contraataque crítico (el jugador sacude la cámara y lo cuenta). */
	virtual void NotifyRiposteLanded() {}

	/** Empuja al personaje (sin daño). Útil para trampas, jefes o hechizos de viento. */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Combat")
	void ApplyKnockback(FVector Direction, float Force);

	/** 0 = sale volando, 1 = no se mueve. Los jefes acorazados tienen valores altos hasta que se les rompe la postura. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat", meta = (ClampMin = 0, ClampMax = 1))
	float KnockbackResistance = 0.f;

	/** Multiplicador del empuje cuando la postura está rota. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat", meta = (ClampMin = 0))
	float PoiseBrokenKnockbackMultiplier = 1.5f;

	UFUNCTION(BlueprintPure, Category = "Dreaming|Combat")
	virtual bool IsHostileTo(const ADreamCharacterBase* Other) const;

	/** Último que nos golpeó. Si caemos a un agujero poco después, la muerte cuenta como suya. */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Combat")
	AActor* GetRecentAttacker() const;

	// --- Agujeros del sueño -------------------------------------------------

	/** Empieza la caída: atraviesa el suelo y muere al terminar FallDuration. */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Holes")
	virtual void FallIntoHole(ADreamHole* Hole, float FallDuration);

	UFUNCTION(BlueprintPure, Category = "Dreaming|Holes")
	bool IsFallingIntoHole() const { return bFallingIntoHole; }

	/** Algunos jefes voladores o ligados al sueño pueden ignorar los agujeros. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Holes")
	bool bImmuneToHoles = false;

	UFUNCTION(BlueprintPure, Category = "Dreaming")
	bool IsDead() const;

	// --- Eventos para Blueprint (animación, efectos, sonido) ---------------

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnAttackStarted(bool bHeavy);

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnHitReceived(float Damage, bool bPoiseBroken);

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnStartedFalling();

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnDied(AActor* Killer, EDreamDeathCause Cause);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void FellOutOfWorld(const UDamageType& DmgType) override;

	UFUNCTION()
	virtual void HandleDeath(AActor* Killer, EDreamDeathCause Cause);

	/** Restaura colisión y movimiento tras una caída o muerte (lo usa el jugador al reaparecer). */
	void ResetFallState();

	/** Baja (o sube) al personaje hasta que sus pies tocan el suelo que tiene debajo. */
	void SnapToFloor();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dreaming|Weapon")
	TObjectPtr<UDreamWeaponData> EquippedWeapon;

	bool bIsAttacking = false;
	bool bIsDodging = false;
	bool bFallingIntoHole = false;
	float StunTimeLeft = 0.f;

private:
	void EndHitStop();

	void ExecuteAttackHit(bool bHeavy);
	void PerformMeleeHit(bool bHeavy);
	void PerformMagicShot(bool bHeavy);
	void FinishAttack();
	void FinishFall();

	TWeakObjectPtr<AActor> LastAttacker;
	float LastAttackerTime = -1000.f;

	FTimerHandle AttackHitTimer;
	FTimerHandle AttackRecoveryTimer;
	FTimerHandle FallTimer;
	FTimerHandle HitStopTimer;
};
