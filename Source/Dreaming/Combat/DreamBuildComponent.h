#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/DreamBuildTypes.h"
#include "DreamBuildComponent.generated.h"

class ADreamPlayerCharacter;
class UDreamPajamaData;
class UDreamStickerData;
class UDreamWeaponData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDreamOnBuildChanged);

/**
 * La build del jugador: todo lo que cambia cómo pega y aguanta Kroker además de sus stats.
 *
 * - Mejora de cada arma (+0 a +10) y su cera de color (afinidad).
 * - Pegatinas equipadas en el pijama (los anillos del género) y las que tiene guardadas.
 * - Efectos secundarios de los stats (Fuerza empuja más, Destreza pega más rápido...).
 * - Carga del equipo, que cambia la voltereta.
 *
 * Calcula los golpes que salen (ComputeWeaponHit) y aplica al personaje los valores derivados
 * (absorciones, postura, resistencia al empuje, regeneración, voltereta...) con RefreshDerivedStats.
 */
UCLASS(ClassGroup = (Dreaming), meta = (BlueprintSpawnableComponent))
class DREAMING_API UDreamBuildComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDreamBuildComponent();

	// --- Armas: mejora y ceras ------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Dreaming|Build")
	FDreamWeaponState GetWeaponState(const UDreamWeaponData* Weapon) const;

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Build")
	void SetWeaponState(UDreamWeaponData* Weapon, const FDreamWeaponState& NewState);

	/** Coste de la siguiente mejora (0 si ya está a +10). */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Build")
	int32 GetNextUpgradeCost(const UDreamWeaponData* Weapon) const;

	/** Mejora un nivel cobrando realidad fragmentada. Solo junto a una lucecita (si bUpgradesNeedNightLight). */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Build")
	bool TryUpgradeWeapon(UDreamWeaponData* Weapon);

	/** Pinta el arma con una cera (cobra realidad; volver a Normal es gratis). */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Build")
	bool TryInfuseWeapon(UDreamWeaponData* Weapon, EDreamInfusion Infusion);

	/** Ceras que ya ha encontrado. Normal siempre está disponible. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Dreaming|Build")
	TArray<EDreamInfusion> UnlockedInfusions;

	UFUNCTION(BlueprintPure, Category = "Dreaming|Build")
	bool IsInfusionUnlocked(EDreamInfusion Infusion) const;

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Build")
	void UnlockInfusion(EDreamInfusion Infusion);

	/** Si mejorar y pintar armas solo se puede hacer sentado en una lucecita de enchufe. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Build")
	bool bUpgradesNeedNightLight = true;

	/** Armas guardadas en el baúl: no pesan ni se pueden usar hasta que se vuelven a coger. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Dreaming|Build")
	TArray<TObjectPtr<UDreamWeaponData>> StoredWeapons;

	/** Pasa un arma de las que lleva encima al baúl (si es la de la mano, cambia a la siguiente). */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Build")
	bool StoreWeapon(UDreamWeaponData* Weapon);

	/** Saca un arma del baúl y la lleva encima. */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Build")
	bool TakeStoredWeapon(UDreamWeaponData* Weapon);

	// --- Pegatinas -----------------------------------------------------------

	/** Pegatinas que tiene (equipadas o no). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Dreaming|Build")
	TArray<TObjectPtr<UDreamStickerData>> OwnedStickers;

	/** Huecos del pijama. Puede haber nullptr (hueco vacío). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Dreaming|Build")
	TArray<TObjectPtr<UDreamStickerData>> EquippedStickers;

	/** Huecos de pegatina disponibles ahora. Se amplían con objetos (hasta MaxStickerSlots). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Dreaming|Build", meta = (ClampMin = 0))
	int32 StickerSlots = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Build", meta = (ClampMin = 1))
	int32 MaxStickerSlots = 5;

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Build")
	void AddSticker(UDreamStickerData* Sticker);

	/** Pega la pegatina en el hueco (la quita de otro hueco si ya estaba). */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Build")
	bool EquipSticker(UDreamStickerData* Sticker, int32 Slot);

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Build")
	void UnequipSticker(int32 Slot);

	UFUNCTION(BlueprintPure, Category = "Dreaming|Build")
	bool IsStickerEquipped(const UDreamStickerData* Sticker) const;

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Build")
	void AddStickerSlot();

	// --- Efectos -------------------------------------------------------------

	/** Suma de un efecto: pijama + pegatinas + stats (con los stats actuales). */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Build")
	float GetModifierTotal(EDreamModifier Type) const;

	/** Igual, pero con otros stats (para previsualizar en el menú de subir nivel). */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Build")
	float GetModifierTotalWithStats(EDreamModifier Type, const FDreamStatBlock& Stats) const;

	/** Solo lo que dan los stats (Fuerza -> empuje, Destreza -> velocidad...). */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Build")
	static float GetStatModifier(EDreamModifier Type, const FDreamStatBlock& Stats);

	// --- Golpes ---------------------------------------------------------------

	/** Golpe ligero o pesado con Weapon (nullptr = puño), con mejora, cera, pegatinas y stats. */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Build")
	FDreamOutgoingHit ComputeWeaponHit(const UDreamWeaponData* Weapon, bool bHeavy, const FDreamStatBlock& Stats) const;

	/** Golpe del ataque especial del arma. */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Build")
	FDreamOutgoingHit ComputeSpecialHit(const UDreamWeaponData* Weapon, const FDreamStatBlock& Stats) const;

	/** 1 = normal; 1.12 = un 12 % más rápido. */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Build")
	float GetAttackSpeed(const UDreamWeaponData* Weapon) const;

	UFUNCTION(BlueprintPure, Category = "Dreaming|Build")
	float GetStaminaCostMultiplier() const;

	UFUNCTION(BlueprintPure, Category = "Dreaming|Build")
	float GetLucidityCostMultiplier() const;

	/** Golpes para cargar el especial de Weapon, con las pegatinas. */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Build")
	int32 GetSpecialChargeHits(const UDreamWeaponData* Weapon) const;

	/** Daño que para el bloqueo con Weapon (0..0.95). */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Build")
	float GetBlockReduction(const UDreamWeaponData* Weapon) const;

	// --- Carga -------------------------------------------------------------------

	/** Peso de las armas que lleva encima y del pijama. */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Build")
	float GetEquipLoad() const;

	UFUNCTION(BlueprintPure, Category = "Dreaming|Build")
	float GetMaxEquipLoad() const;

	UFUNCTION(BlueprintPure, Category = "Dreaming|Build")
	float GetMaxEquipLoadWithStats(const FDreamStatBlock& Stats) const;

	UFUNCTION(BlueprintPure, Category = "Dreaming|Build")
	EDreamEquipLoad GetLoadClass() const;

	// --- Aplicar al personaje -----------------------------------------------

	/**
	 * Recalcula y aplica al personaje todo lo derivado de la build: absorciones, vida/estamina/lucidez
	 * máximas, postura, resistencia al empuje, regeneración, voltereta, gotas y contraataque.
	 * Se llama solo al cambiar de pijama, arma, pegatina, mejora o nivel.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Build")
	void RefreshDerivedStats();

	UPROPERTY(BlueprintAssignable, Category = "Dreaming|Build")
	FDreamOnBuildChanged OnBuildChanged;

protected:
	virtual void BeginPlay() override;

private:
	ADreamPlayerCharacter* GetPlayer() const;
	bool CanEditWeaponsNow() const;
	float GetEquipmentModifier(EDreamModifier Type) const;
	void CaptureBaseValues();

	UFUNCTION()
	void HandleLevelChanged(int32 NewLevel, EDreamStat RaisedStat);

	UPROPERTY(SaveGame)
	TMap<TObjectPtr<UDreamWeaponData>, FDreamWeaponState> WeaponStates;

	// Valores del personaje sin build (se guardan la primera vez).
	bool bCapturedBase = false;
	float BaseMaxPoise = 50.f;
	float BaseKnockbackResistance = 0.f;
	float BaseStaminaRegen = 45.f;
	float BaseDodgeDistance = 340.f;
	float BaseBackstepDistance = 190.f;
	float BaseDodgeMoveTime = 0.34f;
	float BaseDodgeDuration = 0.42f;
	float BaseDodgeInvulnerability = 0.3f;
	float BaseDodgeStaminaCost = 20.f;
	float BaseEyeDropHeal = 0.4f;
	float BaseRiposteMultiplier = 3.f;
};
