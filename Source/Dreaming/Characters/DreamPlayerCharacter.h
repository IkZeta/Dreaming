#pragma once

#include "CoreMinimal.h"
#include "Characters/DreamCharacterBase.h"
#include "Combat/DreamWeaponData.h"
#include "DreamPlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class ADreamNightLight;
class ADreamRealityPickup;
class UDreamPajamaData;
class UDreamSaveGame;
class UDreamBuildComponent;
struct FInputActionValue;

/** Cuántas veces ha hecho cada cosa el jugador (lo usa el gato del tutorial para saber si ya lo ha aprendido). */
struct FDreamActionCounters
{
	int32 LightAttacks = 0;
	int32 HeavyAttacks = 0;
	int32 Dodges = 0;
	int32 Blocks = 0;
	int32 Parries = 0;
	int32 LockOns = 0;
	int32 Specials = 0;
	int32 Kills = 0;
	int32 Climbs = 0;
};

/** Acciones que se pueden pulsar un poco antes de que acabe la anterior. */
enum class EDreamBufferedAction : uint8 { None, Light, Heavy, Dodge, Special };

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDreamOnRealityChanged, int32, NewAmount);

/**
 * Personaje del jugador.
 *
 * Controles por defecto (teclado y ratón / mando). Si no se asignan assets de
 * Enhanced Input en el Blueprint, se crean en código con estas teclas:
 *
 *   Moverse          WASD                         / Stick izquierdo
 *   Cámara           Ratón                        / Stick derecho
 *   Ataque ligero    Clic izquierdo (pulsar)      / RB (R1)
 *   Ataque pesado    Clic izquierdo (mantener)    / RT (R2)
 *   Bloquear/parry   Clic derecho (mantener)      / LB (L1)  (parry = bloquear justo antes del golpe)
 *   Ataque especial  Espacio                      / LT (L2)  (se carga acertando golpes)
 *   Voltereta        Shift                        / B (Círculo)
 *   Interactuar      F                            / A (Cruz)
 *   Fijar objetivo   Q o rueda (pulsar: fijar o cambiar de enemigo, mantener: soltar) / R3
 *   Gotas ojos       R                            / X (Cuadrado)
 *   Cambiar arma     Tab                          / Cruceta derecha
 *
 *   No hay salto: como en los soulslike, se esquiva rodando.
 */
UCLASS(Blueprintable)
class DREAMING_API ADreamPlayerCharacter : public ADreamCharacterBase
{
	GENERATED_BODY()

public:
	ADreamPlayerCharacter();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	// --- Realidad fragmentada (las "almas") -------------------------------

	UFUNCTION(BlueprintPure, Category = "Dreaming|Reality")
	int32 GetReality() const { return FragmentedReality; }

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Reality")
	void AddReality(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Reality")
	bool SpendReality(int32 Amount);

	/** Lo llama la mancha de realidad al recogerse. */
	void ClearDroppedReality(ADreamRealityPickup* Pickup);

	UPROPERTY(BlueprintAssignable, Category = "Dreaming|Reality")
	FDreamOnRealityChanged OnRealityChanged;

	/** Clase de la mancha de realidad que se deja al morir (puedes poner un Blueprint con efectos). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dreaming|Reality")
	TSubclassOf<ADreamRealityPickup> RealityPickupClass;

	// --- Lucecitas y subir de nivel ----------------------------------------

	/** Se sienta junto a la lucecita: abre su menú (descansar, subir de nivel, levantarse). */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Rest")
	void SitAtNightLight(ADreamNightLight* NightLight);

	/**
	 * Opción "Descansar" de la lucecita: recupera todo, recarga las gotas para los ojos,
	 * fija el punto de reaparición y devuelve a los enemigos a su sitio.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Rest")
	bool RestAtNightLight();

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Rest")
	void LeaveNightLight();

	UFUNCTION(BlueprintPure, Category = "Dreaming|Rest")
	bool IsAtNightLight() const { return bIsAtNightLight; }

	/** La lucecita junto a la que está sentado (o la última usada). */
	ADreamNightLight* GetCurrentNightLight() const { return LastNightLight.Get(); }

	UFUNCTION(BlueprintPure, Category = "Dreaming|Rest")
	int32 GetNextLevelCost() const;

	/**
	 * Sistema "a lo Dark Souls": el gato recibe un reparto de puntos ya previsualizado
	 * y lo confirma de golpe, cobrando el coste de todos los niveles. Solo sentado en una lucecita.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Rest")
	bool TryConfirmLevelUp(const FDreamStatBlock& NewStats);

	/** Sube un stat pagando realidad. Solo funciona descansando en una lucecita. */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Rest")
	bool TryLevelUp(EDreamStat Stat);

	// --- Viaje entre lucecitas (DreamPlayerProgress.cpp) ---------------------

	/**
	 * Viaja desde la lucecita en la que está sentado a otra ya encendida: fundido a negro,
	 * aparece sentado junto a la otra y descansa allí (como al descansar: los enemigos vuelven a su sitio).
	 */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Rest")
	bool TravelToNightLight(ADreamNightLight* Target);

	UFUNCTION(BlueprintPure, Category = "Dreaming|Rest")
	bool IsTravelling() const { return bIsTravelling; }

	/** Segundos del fundido a negro (ida y vuelta) al viajar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Rest", meta = (ClampMin = 0))
	float TravelFadeSeconds = 0.6f;

	// --- Partida guardada (DreamPlayerProgress.cpp) ----------------------------

	/** Vuelca stats, realidad, gotas, equipo, lucecita de reaparición y mancha a la partida. */
	void ExportProgress(UDreamSaveGame* Save) const;

	/** Aplica stats, realidad, gotas y equipo de la partida (no mueve a Kroker). */
	void ImportProgress(const UDreamSaveGame* Save);

	/** La fija como lucecita de reaparición y pone a Kroker de pie delante de ella. */
	void PlaceAtNightLight(ADreamNightLight* NightLight);

	/** Vuelve a dejar la mancha de realidad de una partida guardada (sustituye a la que hubiera). */
	void RestoreDroppedReality(const FVector& Location, int32 Amount);

	// --- Gotas para los ojos (curación con cargas, el "estus" de Dreaming) ---
	// El gato las regala tras la primera subida de nivel y se recargan al descansar.

	UFUNCTION(BlueprintPure, Category = "Dreaming|Heal")
	bool HasEyeDrops() const { return bHasEyeDrops; }

	/** Da las gotas para los ojos (con todas las cargas). No hace nada si ya las tiene. */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Heal")
	void GrantEyeDrops();

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnReceivedEyeDrops();

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Heal")
	bool TryUseEyeDrops();

	UFUNCTION(BlueprintPure, Category = "Dreaming|Heal")
	int32 GetEyeDropCharges() const { return EyeDropCharges; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Dreaming|Heal", meta = (ClampMin = 0))
	int32 MaxEyeDropCharges = 3;

	/** Fracción de la vida máxima que cura cada trago. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Heal", meta = (ClampMin = 0, ClampMax = 1))
	float EyeDropHealFraction = 0.4f;

	/** Tiempo que tarda en beber, durante el que no puede hacer otra cosa. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Heal")
	float EyeDropUseDuration = 0.9f;

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnUsedEyeDrops();

	// --- Armas equipables -------------------------------------------------

	/** Armas que lleva encima. Cambiar arma recorre esta lista. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Weapon")
	TArray<TObjectPtr<UDreamWeaponData>> WeaponSlots;

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Weapon")
	void CycleWeapon();

	// --- Build: mejoras, ceras, pegatinas y carga --------------------------------

	/** Mejora y cera de cada arma, pegatinas, efectos de los stats y carga (ver UDreamBuildComponent). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dreaming|Build")
	TObjectPtr<UDreamBuildComponent> Build;

	virtual void EquipWeapon(UDreamWeaponData* NewWeapon) override;
	virtual FDreamOutgoingHit BuildAttackHit(bool bHeavy) const override;
	virtual float GetAttackStaminaCost(bool bHeavy) const override;
	virtual float GetAttackLucidityCost(bool bHeavy) const override;
	virtual float GetAttackSpeedMultiplier() const override;

	// --- Pijama (armadura) -----------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Pajama")
	void EquipPajama(UDreamPajamaData* NewPajama);

	UFUNCTION(BlueprintPure, Category = "Dreaming|Pajama")
	UDreamPajamaData* GetEquippedPajama() const { return EquippedPajama; }

	// --- Esquiva ---------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Combat")
	bool TryDodge();

	/** Distancia que recorre la voltereta (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat")
	float DodgeDistance = 340.f;

	/** Distancia del paso atrás (sin dirección). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat")
	float BackstepDistance = 190.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat")
	float DodgeStaminaCost = 20.f;

	/** Hasta cuándo no se puede atacar ni volver a rodar (las acciones pulsadas antes se encadenan al acabar). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat")
	float DodgeDuration = 0.42f;

	/** Tiempo de desplazamiento. Después ya se puede andar: la voltereta enlaza con la carrera sin pararse. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat")
	float DodgeMoveTime = 0.34f;

	/** Frames de invulnerabilidad: empiezan al instante y duran esto (segundos). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat")
	float DodgeInvulnerability = 0.3f;

	/** Segundos que se recuerda una acción pulsada mientras se estaba ocupado. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	float InputBufferTime = 0.3f;

	UFUNCTION(BlueprintPure, Category = "Dreaming|Combat")
	bool IsDodgeInvulnerable() const { return bDodgeInvulnerable; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dreaming|Combat")
	TObjectPtr<UAnimMontage> DodgeMontage;

	// --- Bloqueo y parry --------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Combat")
	void StartBlocking();

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Combat")
	void StopBlocking();

	UFUNCTION(BlueprintPure, Category = "Dreaming|Combat")
	bool IsBlocking() const { return bIsBlocking; }

	/** Si el golpe llega en estos segundos tras empezar a bloquear, es un parry: no hace daño y rompe la postura del atacante. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat")
	float ParryWindow = 0.2f;

	/** Estamina que cuesta parar cada punto de daño al bloquear. Sin estamina, la guardia se rompe. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat")
	float BlockStaminaPerDamage = 0.5f;

	/** Velocidad al andar bloqueando, respecto a la normal. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat")
	float BlockMoveSpeedMultiplier = 0.45f;

	/** Segundos sin poder bloquear tras romperse la guardia. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat")
	float GuardBreakDuration = 1.2f;

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnParried(ADreamCharacterBase* Attacker);

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnBlockedHit(float DamageBlocked, bool bBrokeGuard);

	// --- Ataque especial (Espacio / LT) -----------------------------------

	/** Lanza el especial del arma si está cargado. */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Combat")
	bool TrySpecialAttack();

	UFUNCTION(BlueprintPure, Category = "Dreaming|Combat")
	int32 GetSpecialCharge() const { return SpecialCharge; }

	/** Golpes necesarios para el especial del arma equipada. */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Combat")
	int32 GetSpecialChargeMax() const;

	UFUNCTION(BlueprintPure, Category = "Dreaming|Combat")
	bool IsSpecialReady() const { return GetSpecialChargeMax() > 0 && SpecialCharge >= GetSpecialChargeMax(); }

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnSpecialAttack(EDreamSpecialAttack Special);

	virtual void NotifyHitLanded(ADreamCharacterBase* Target) override;
	virtual void ReceiveDreamHit(float Damage, float PoiseDamage, FVector Direction, float KnockbackForce, AActor* HitInstigator) override;

	virtual void NotifyRiposteLanded() override;

	/** Segundos tras un parry en los que el siguiente golpe es un contraataque crítico. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat", meta = (ClampMin = 0))
	float RiposteWindow = 1.6f;

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnRiposte();

	/** Sacude la cámara (centímetros de desplazamiento) durante Duration segundos. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void AddCameraShake(float Strength, float Duration);

	/** 0 = sin sacudidas (opción de accesibilidad), 1 = normal. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (ClampMin = 0, ClampMax = 2))
	float CameraShakeScale = 1.f;

	// --- Contadores (los usa el gato del tutorial) ------------------------

	const FDreamActionCounters& GetActionCounters() const { return Counters; }

	/** Lo llama el enemigo al morir por nuestra culpa. */
	void NotifyEnemyDefeated() { ++Counters.Kills; }

	// --- Escaleras de mano ------------------------------------------------

	/** Lo usa ADreamLadder: mientras sube o baja no se controla al personaje. */
	void SetClimbing(bool bClimbing);

	UFUNCTION(BlueprintPure, Category = "Dreaming|Movement")
	bool IsClimbing() const { return bIsClimbing; }

	// --- Fijar objetivo --------------------------------------------------

	/** Sin objetivo: fija el mejor. Con objetivo: pasa al siguiente enemigo (o suelta si no hay otro). */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Combat")
	void ToggleLockOn();

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Combat")
	void ReleaseLockOn();

	UFUNCTION(BlueprintPure, Category = "Dreaming|Combat")
	ADreamCharacterBase* GetLockOnTarget() const { return LockOnTarget.Get(); }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat")
	float LockOnRange = 1800.f;

	// --- Interacción -----------------------------------------------------

	/** Lo más cercano con lo que se puede interactuar (para mostrar el aviso en la UI). */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Interaction")
	AActor* FindBestInteractable() const;

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Interaction")
	void TryInteract();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Interaction")
	float InteractionRadius = 220.f;

	// --- Eventos para Blueprint / UI -------------------------------------

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnSatAtNightLight(ADreamNightLight* NightLight);

	/** Ha elegido "Descansar" en la lucecita. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnRested(ADreamNightLight* NightLight);

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnLeftNightLight();

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnRespawned();

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnDodged();

	// --- Enhanced Input (opcional: si se dejan vacíos se crean en código) --

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> LookMouseAction;

	/** Separada del ratón porque el stick se escala por tiempo (grados por segundo). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> LookGamepadAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> BlockAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> SpecialAttackAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> LockOnReleaseAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> LightAttackAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> HeavyAttackAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> DodgeAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> LockOnAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> HealAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> SwitchWeaponAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	float MouseSensitivity = 1.f;

	/** Grados por segundo con el stick a tope. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	float GamepadLookRate = 160.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	bool bInvertLookY = false;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;
	virtual void HandleDeath(AActor* Killer, EDreamDeathCause Cause) override;

private:
	void BuildDefaultInputIfNeeded();
	void AddMappingContext();

	void Input_Move(const FInputActionValue& Value);
	void Input_LookMouse(const FInputActionValue& Value);
	void Input_LookGamepad(const FInputActionValue& Value);
	void Input_LightAttack();
	void Input_HeavyAttack();
	void Input_Dodge();
	void Input_Interact();
	void Input_LockOn();
	void Input_LockOnRelease();
	void Input_BlockStart();
	void Input_BlockStop();
	void Input_Special();
	void Input_Heal();
	void Input_SwitchWeapon();
	void FinishDrinking();

	void FinishDodge();
	void EndInvulnerability();
	void Respawn();
	void UpdateLockOn(float DeltaSeconds);
	void SetLockOnTarget(ADreamCharacterBase* NewTarget);
	ADreamCharacterBase* FindLockOnCandidate() const;
	ADreamCharacterBase* FindNextLockOnTarget() const;
	void TickDodge(float DeltaSeconds);
	void TickSpecial(float DeltaSeconds);
	void PlaySpecialAnimation(const UDreamWeaponData* Weapon);
	void EndDodgeMovement();

	bool ExecuteAction(EDreamBufferedAction Action);
	void RequestAction(EDreamBufferedAction Action);
	void TickInputBuffer();
	EDreamBufferedAction BufferedAction = EDreamBufferedAction::None;
	float BufferedActionTime = -100.f;
	void ExecuteSpecial();
	void FinishSpecial();
	void EndGuardBreak();

	UPROPERTY(SaveGame)
	int32 FragmentedReality = 0;

	UPROPERTY()
	TWeakObjectPtr<ADreamRealityPickup> DroppedReality;

	UPROPERTY()
	TWeakObjectPtr<ADreamNightLight> LastNightLight;

	UPROPERTY()
	TWeakObjectPtr<ADreamCharacterBase> LockOnTarget;

	FTransform RespawnTransform;
	FVector LastSafeLocation = FVector::ZeroVector;
	FVector SafeLocationCandidate = FVector::ZeroVector;
	float SafeLocationTimer = 0.f;

	bool bIsAtNightLight = false;
	bool bIsDrinking = false;

	UPROPERTY(EditAnywhere, Category = "Dreaming|Pajama")
	TObjectPtr<UDreamPajamaData> EquippedPajama;


	UPROPERTY(SaveGame)
	int32 EyeDropCharges = 0;

	UPROPERTY(EditAnywhere, SaveGame, Category = "Dreaming|Heal")
	bool bHasEyeDrops = false;

	FTimerHandle DrinkTimer;

	UPROPERTY(EditAnywhere, Category = "Dreaming|Respawn")
	float RespawnDelay = 3.f;

	FTimerHandle DodgeTimer;
	FTimerHandle InvulnerabilityTimer;
	FTimerHandle SpecialHitTimer;
	FTimerHandle SpecialRecoveryTimer;
	FTimerHandle GuardBreakTimer;

	// Voltereta
	FVector DodgeDirection = FVector::ZeroVector;
	float DodgeElapsed = 0.f;
	float DodgeTravel = 0.f;
	float SavedGroundFriction = 8.f;
	float SavedBrakingDeceleration = 2048.f;
	bool bDodgeInvulnerable = false;
	bool bDodgeMoving = false;

	// Bloqueo
	bool bIsBlocking = false;
	bool bGuardBroken = false;
	float BlockStartTime = -100.f;
	float SavedMaxWalkSpeed = 600.f;

	// Especial
	int32 SpecialCharge = 0;
	bool bPerformingSpecial = false;
	float SpecialSpinLeft = 0.f;

	void TickCameraShake();
	float ShakeStrength = 0.f;
	float ShakeDuration = 0.f;
	float ShakeTimeLeft = 0.f;
	float SpecialSpinDelay = 0.f;

	FDreamActionCounters Counters;

	bool bIsClimbing = false;
	FTimerHandle RespawnTimer;

	// Viaje entre lucecitas
	void FinishTravel(TWeakObjectPtr<ADreamNightLight> Target);
	void NotifySaveSystemReady();
	bool bIsTravelling = false;
	FTimerHandle TravelTimer;
	/** Lucecita de reaparición (la del último descanso), para la partida guardada. */
	TWeakObjectPtr<ADreamNightLight> RespawnNightLight;
};
