#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Core/DreamTypes.h"
#include "DreamWeaponData.generated.h"

class ADreamProjectile;
class UAnimMontage;
class UStaticMesh;

/**
 * Definición de un arma. Se crea un DataAsset por arma en el editor
 * (Bate, Almohada, Libro, Pistola de dedos...).
 *
 * - Energía: golpe cuerpo a cuerpo. Escala con Fuerza/Destreza. Empuja fuerte.
 * - Mágica: lanza un proyectil y gasta Lucidez. Escala con Imaginación.
 */
UCLASS(BlueprintType)
class DREAMING_API UDreamWeaponData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	EDreamWeaponCategory WeaponCategory = EDreamWeaponCategory::Energy;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UStaticMesh> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FVector MeshScale = FVector::OneVector;

	/** Socket de la malla del personaje donde se engancha el arma. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FName AttachSocket = TEXT("hand_r");

	// --- Daño y escalado ----------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = 0))
	float BaseDamage = 100.f;

	/** Letra de escalado por stat. Ej: Bate -> Fuerza B, Destreza D. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	TMap<EDreamStat, EDreamScalingGrade> Scaling;

	/** Stats mínimos para usarla bien. Si no se cumplen, pega mucho menos y no escala. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	TMap<EDreamStat, int32> Requirements;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = 0))
	float HeavyDamageMultiplier = 1.6f;

	// --- Empuje y postura ---------------------------------------------

	/** Fuerza del empuje. Clave para tirar enemigos a los agujeros del sueño. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knockback", meta = (ClampMin = 0))
	float KnockbackForce = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knockback", meta = (ClampMin = 0))
	float HeavyKnockbackMultiplier = 1.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knockback", meta = (ClampMin = 0))
	float PoiseDamage = 15.f;

	// --- Coste y ritmo ------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = 0))
	float StaminaCost = 18.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = 0))
	float HeavyStaminaMultiplier = 1.7f;

	/** Segundos desde que empieza el ataque hasta que golpea o dispara. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = 0))
	float HitDelay = 0.25f;

	/** Segundos totales del ataque antes de poder actuar otra vez. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = 0))
	float Recovery = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> LightAttackMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> HeavyAttackMontage;

	// --- Energía (cuerpo a cuerpo) --------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Energy", meta = (EditCondition = "WeaponCategory == EDreamWeaponCategory::Energy"))
	float MeleeRange = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Energy", meta = (EditCondition = "WeaponCategory == EDreamWeaponCategory::Energy"))
	float MeleeRadius = 60.f;

	// --- Mágica (proyectil) ---------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic", meta = (EditCondition = "WeaponCategory == EDreamWeaponCategory::Magic"))
	TSubclassOf<ADreamProjectile> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic", meta = (EditCondition = "WeaponCategory == EDreamWeaponCategory::Magic"))
	float LucidityCost = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic", meta = (EditCondition = "WeaponCategory == EDreamWeaponCategory::Magic"))
	float HeavyLucidityMultiplier = 2.f;

	// --- Cálculos -------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool MeetsRequirements(const FDreamStatBlock& Stats) const;

	/** Daño final según los stats del portador. */
	UFUNCTION(BlueprintPure, Category = "Weapon")
	float CalculateDamage(const FDreamStatBlock& Stats, bool bHeavy) const;

	UFUNCTION(BlueprintPure, Category = "Weapon")
	float GetKnockback(bool bHeavy) const { return KnockbackForce * (bHeavy ? HeavyKnockbackMultiplier : 1.f); }

	UFUNCTION(BlueprintPure, Category = "Weapon")
	float GetPoiseDamage(bool bHeavy) const { return PoiseDamage * (bHeavy ? HeavyKnockbackMultiplier : 1.f); }

	UFUNCTION(BlueprintPure, Category = "Weapon")
	float GetStaminaCost(bool bHeavy) const { return StaminaCost * (bHeavy ? HeavyStaminaMultiplier : 1.f); }

	UFUNCTION(BlueprintPure, Category = "Weapon")
	float GetLucidityCost(bool bHeavy) const { return LucidityCost * (bHeavy ? HeavyLucidityMultiplier : 1.f); }

	/** Letra de escalado para mostrar en la UI. */
	UFUNCTION(BlueprintPure, Category = "Weapon")
	EDreamScalingGrade GetScalingGrade(EDreamStat Stat) const;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;
};
