#pragma once

#include "CoreMinimal.h"
#include "Characters/DreamCharacterBase.h"
#include "DreamPlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class ADreamNightLight;
class ADreamRealityPickup;
class UDreamPajamaData;
struct FInputActionValue;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDreamOnRealityChanged, int32, NewAmount);

/**
 * Personaje del jugador.
 *
 * Controles por defecto (teclado y ratón / mando). Si no se asignan assets de
 * Enhanced Input en el Blueprint, se crean en código con estas teclas:
 *
 *   Moverse          WASD                 / Stick izquierdo
 *   Cámara           Ratón                / Stick derecho
 *   Ataque ligero    Clic izquierdo       / RB (R1)
 *   Ataque pesado    Clic derecho         / RT (R2)
 *   Esquivar         Espacio              / B (Círculo)
 *   Interactuar      E                    / A (Cruz)
 *   Saltar           F                    / Y (Triángulo)
 *   Fijar objetivo   Rueda (clic) o Q     / R3
 *   Gotas ojos       R                    / X (Cuadrado)
 *   Cambiar arma     Tab                  / Cruceta derecha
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

	// --- Pijama (armadura) -----------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Pajama")
	void EquipPajama(UDreamPajamaData* NewPajama);

	UFUNCTION(BlueprintPure, Category = "Dreaming|Pajama")
	UDreamPajamaData* GetEquippedPajama() const { return EquippedPajama; }

	// --- Esquiva ---------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Combat")
	bool TryDodge();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat")
	float DodgeSpeed = 950.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat")
	float DodgeStaminaCost = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat")
	float DodgeDuration = 0.6f;

	/** Frames de invulnerabilidad al esquivar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Combat")
	float DodgeInvulnerability = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dreaming|Combat")
	TObjectPtr<UAnimMontage> DodgeMontage;

	// --- Fijar objetivo --------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Combat")
	void ToggleLockOn();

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
	TObjectPtr<UInputAction> JumpAction;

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
	void Input_Jump();
	void Input_StopJump();
	void Input_Heal();
	void Input_SwitchWeapon();
	void FinishDrinking();

	void FinishDodge();
	void EndInvulnerability();
	void Respawn();
	void UpdateLockOn(float DeltaSeconds);
	void SetLockOnTarget(ADreamCharacterBase* NewTarget);
	ADreamCharacterBase* FindLockOnCandidate() const;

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

	/** Valores sin pijama, para poder cambiarlo sin acumular bonus. */
	float BaseMaxPoise = -1.f;
	float BaseKnockbackResistance = -1.f;

	UPROPERTY(SaveGame)
	int32 EyeDropCharges = 0;

	UPROPERTY(EditAnywhere, SaveGame, Category = "Dreaming|Heal")
	bool bHasEyeDrops = false;

	FTimerHandle DrinkTimer;

	UPROPERTY(EditAnywhere, Category = "Dreaming|Respawn")
	float RespawnDelay = 3.f;

	FTimerHandle DodgeTimer;
	FTimerHandle InvulnerabilityTimer;
	FTimerHandle RespawnTimer;
};
