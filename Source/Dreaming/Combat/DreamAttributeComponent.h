#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/DreamTypes.h"
#include "DreamAttributeComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDreamOnAttributeChanged, float, Current, float, Max);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDreamOnDeath, AActor*, Killer, EDreamDeathCause, Cause);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDreamOnPoiseBroken);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDreamOnLevelChanged, int32, NewLevel, EDreamStat, RaisedStat);

/**
 * Stats, nivel, vida, estamina, lucidez (maná) y postura.
 * Lo usan tanto el jugador como los enemigos.
 */
UCLASS(ClassGroup = (Dreaming), meta = (BlueprintSpawnableComponent))
class DREAMING_API UDreamAttributeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDreamAttributeComponent();

	// --- Stats y nivel ---------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category = "Dreaming|Stats")
	FDreamStatBlock Stats;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category = "Dreaming|Stats", meta = (ClampMin = 1))
	int32 Level = 1;

	/** Coste en realidad fragmentada para pasar de Level a Level + 1. */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Stats")
	static int32 GetLevelUpCost(int32 CurrentLevel);

	UFUNCTION(BlueprintPure, Category = "Dreaming|Stats")
	int32 GetStat(EDreamStat Stat) const { return Stats.Get(Stat); }

	UFUNCTION(BlueprintPure, Category = "Dreaming|Stats")
	bool CanRaiseStat(EDreamStat Stat) const;

	/** Sube un punto el stat y un nivel. No cobra: eso lo hace quien llama (ver ADreamPlayerCharacter::TryLevelUp). */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Stats")
	bool RaiseStat(EDreamStat Stat);

	// --- Valores derivados -----------------------------------------------

	/** Valores derivados para un bloque de stats cualquiera (para previsualizar al subir de nivel). */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Attributes")
	float ComputeMaxHealth(const FDreamStatBlock& InStats) const;

	UFUNCTION(BlueprintPure, Category = "Dreaming|Attributes")
	float ComputeMaxStamina(const FDreamStatBlock& InStats) const;

	UFUNCTION(BlueprintPure, Category = "Dreaming|Attributes")
	float ComputeMaxLucidity(const FDreamStatBlock& InStats) const;

	/** Coste total de subir Count niveles seguidos empezando en FromLevel. */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Stats")
	static int32 GetCostForLevels(int32 FromLevel, int32 Count);

	/**
	 * Aplica de golpe un reparto de puntos (cada stat >= el actual). Sube un nivel por punto.
	 * No cobra: lo hace quien llama.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Stats")
	bool ApplyStatAllocation(const FDreamStatBlock& NewStats);

	/** Puntos de diferencia entre NewStats y los stats actuales (-1 si alguno baja o se pasa de 99). */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Stats")
	int32 CountAllocatedPoints(const FDreamStatBlock& NewStats) const;

	UFUNCTION(BlueprintPure, Category = "Dreaming|Attributes")
	float GetMaxHealth() const;

	UFUNCTION(BlueprintPure, Category = "Dreaming|Attributes")
	float GetMaxStamina() const;

	UFUNCTION(BlueprintPure, Category = "Dreaming|Attributes")
	float GetMaxLucidity() const;

	UFUNCTION(BlueprintPure, Category = "Dreaming|Attributes")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "Dreaming|Attributes")
	float GetStamina() const { return Stamina; }

	UFUNCTION(BlueprintPure, Category = "Dreaming|Attributes")
	float GetLucidity() const { return LucidityPoints; }

	UFUNCTION(BlueprintPure, Category = "Dreaming|Attributes")
	float GetPoise() const { return Poise; }

	UFUNCTION(BlueprintPure, Category = "Dreaming|Attributes")
	bool IsDead() const { return bDead; }

	// --- Vida ----------------------------------------------------------------

	/**
	 * Aplica daño. Devuelve el daño real hecho.
	 * Se multiplica por DamageTakenMultiplier (0 = inmune, como un enemigo acorazado).
	 */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Attributes")
	float ApplyDamage(float Amount, AActor* DamageInstigator);

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Attributes")
	void Heal(float Amount);

	/** Muerte instantánea (agujeros del sueño, caer fuera del mundo...). */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Attributes")
	void Kill(AActor* Killer, EDreamDeathCause Cause);

	/** Recupera todo y quita el estado de muerte (al descansar o reaparecer). */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Attributes")
	void RestoreAll();

	/** Escala la vida máxima (enemigos flojos < 1, matones y jefes > 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Attributes", meta = (ClampMin = 0.05))
	float MaxHealthScale = 1.f;

	/** Multiplicador de daño recibido. 1 = normal, 0 = inmune al daño (solo se le vence tirándolo a un agujero). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Attributes", meta = (ClampMin = 0))
	float DamageTakenMultiplier = 1.f;

	/** Si es true, los golpes lo dejan con 1 de vida como mínimo: solo se le vence tirándolo a un agujero. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Attributes")
	bool bCannotDieFromDamage = false;

	/**
	 * Absorción de cada tipo de daño (0.2 = recibe un 20 % menos de ese tipo; negativo = débil a él).
	 * Al jugador se la pone UDreamBuildComponent (pijama, pegatinas y stats); a los enemigos, su diseño.
	 * La aplica el atacante con FDreamOutgoingHit::ResolveDamageAgainst, antes que DamageTakenMultiplier.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Attributes", meta = (ClampMin = -1, ClampMax = 0.95))
	float EnergyAbsorption = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Attributes", meta = (ClampMin = -1, ClampMax = 0.95))
	float MagicAbsorption = 0.f;

	/** Bonus de pegatinas a la vida, estamina y lucidez máximas (0.1 = +10 %). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Attributes")
	float BonusMaxHealthPct = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Attributes")
	float BonusMaxStaminaPct = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Attributes")
	float BonusMaxLucidityPct = 0.f;

	/** Tras cambiar bonus o equipo: recorta los valores actuales a los nuevos máximos y avisa a la UI. */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Attributes")
	void RefreshMaxValues();

	/** Mientras sea true (frames de invulnerabilidad de la esquiva) no recibe daño. */
	UPROPERTY(BlueprintReadWrite, Category = "Dreaming|Attributes")
	bool bInvulnerable = false;

	// --- Estamina y lucidez -------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Dreaming|Attributes")
	bool HasStamina() const { return Stamina > 0.f; }

	/** Gasta estamina. Como en el género, se puede actuar con algo de estamina aunque no llegue al coste. */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Attributes")
	bool ConsumeStamina(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Attributes")
	bool ConsumeLucidity(float Amount);

	/** Devuelve lucidez (golpes con la cera azul, pegatinas...). */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Attributes")
	void RestoreLucidity(float Amount);

	/** Lucidez que se recupera sola por segundo (0 = solo al descansar). Depende de la Lucidez y las pegatinas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Attributes", meta = (ClampMin = 0))
	float LucidityRegenPerSecond = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Attributes")
	float StaminaRegenPerSecond = 45.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Attributes")
	float StaminaRegenDelay = 0.8f;

	// --- Postura (para romper la guardia y empujar) -----------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Poise", meta = (ClampMin = 0))
	float MaxPoise = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Poise")
	float PoiseRegenPerSecond = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Poise")
	float PoiseRegenDelay = 2.f;

	/** Cuánto dura la postura rota antes de recuperarse del todo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Poise")
	float PoiseBrokenDuration = 2.5f;

	/** Resta postura. Devuelve true si la postura se rompe con este golpe o ya estaba rota. */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Poise")
	bool ApplyPoiseDamage(float Amount);

	UFUNCTION(BlueprintPure, Category = "Dreaming|Poise")
	bool IsPoiseBroken() const { return bPoiseBroken; }

	// --- Eventos ---------------------------------------------------------

	UPROPERTY(BlueprintAssignable, Category = "Dreaming|Events")
	FDreamOnAttributeChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Dreaming|Events")
	FDreamOnAttributeChanged OnStaminaChanged;

	UPROPERTY(BlueprintAssignable, Category = "Dreaming|Events")
	FDreamOnAttributeChanged OnLucidityChanged;

	UPROPERTY(BlueprintAssignable, Category = "Dreaming|Events")
	FDreamOnAttributeChanged OnPoiseChanged;

	UPROPERTY(BlueprintAssignable, Category = "Dreaming|Events")
	FDreamOnPoiseBroken OnPoiseBroken;

	UPROPERTY(BlueprintAssignable, Category = "Dreaming|Events")
	FDreamOnDeath OnDeath;

	UPROPERTY(BlueprintAssignable, Category = "Dreaming|Events")
	FDreamOnLevelChanged OnLevelChanged;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void BroadcastAll();
	void Die(AActor* Killer, EDreamDeathCause Cause);

	float Health = 0.f;
	float Stamina = 0.f;
	float LucidityPoints = 0.f;
	float Poise = 0.f;

	float TimeSinceStaminaUse = 0.f;
	float TimeSincePoiseDamage = 0.f;
	float PoiseBrokenTimeLeft = 0.f;

	bool bDead = false;
	bool bPoiseBroken = false;
};
