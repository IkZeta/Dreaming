#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Core/DreamTypes.h"
#include "Combat/DreamBuildTypes.h"
#include "DreamWeaponData.generated.h"

class ADreamProjectile;
class UAnimMontage;
class UStaticMesh;

/** Cómo es el ataque especial de cada arma (Espacio / LT). */
UENUM(BlueprintType)
enum class EDreamSpecialAttack : uint8
{
	/** Barrido amplio delante, con mucho empuje (bate). */
	Sweep,
	/** Golpe en el suelo alrededor, empuja a todos hacia fuera (almohada). */
	Slam,
	/** Abanico de proyectiles (libro de cuentos). */
	Volley,
	/** Un disparo enorme y potente (pistola de dedos). */
	BigShot
};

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

	/** Peso para la carga del equipo (ver UDreamBuildComponent). Bate 6, almohada 3, pistola de dedos 1... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = 0))
	float Weight = 3.f;

	/** Si se puede pintar con ceras (cambiar de afinidad). Las armas únicas de jefe no. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	bool bCanBeInfused = true;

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
	float MeleeRange = 130.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Energy", meta = (EditCondition = "WeaponCategory == EDreamWeaponCategory::Energy"))
	float MeleeRadius = 60.f;

	/** Ángulo del golpe delante del personaje (grados). El pesado barre un poco más. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Energy", meta = (EditCondition = "WeaponCategory == EDreamWeaponCategory::Energy"))
	float MeleeArcDegrees = 110.f;

	// --- Mágica (proyectil) ---------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic", meta = (EditCondition = "WeaponCategory == EDreamWeaponCategory::Magic"))
	TSubclassOf<ADreamProjectile> ProjectileClass;

	/** Velocidad del proyectil en cm/s (0 = la de su clase). Burbujas lentas, linterna rapidísima... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic", meta = (ClampMin = 0, EditCondition = "WeaponCategory == EDreamWeaponCategory::Magic"))
	float ProjectileSpeed = 0.f;

	/** Tamaño del proyectil (1 = el de su clase). También agranda su colisión. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic", meta = (ClampMin = 0.1, EditCondition = "WeaponCategory == EDreamWeaponCategory::Magic"))
	float ProjectileScale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic", meta = (EditCondition = "WeaponCategory == EDreamWeaponCategory::Magic"))
	float LucidityCost = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic", meta = (EditCondition = "WeaponCategory == EDreamWeaponCategory::Magic"))
	float HeavyLucidityMultiplier = 2.f;

	// --- Ataque especial (se carga golpeando) ------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special")
	EDreamSpecialAttack SpecialAttack = EDreamSpecialAttack::Sweep;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special")
	FText SpecialName;

	/** Golpes que hay que acertar para tener cargado el especial. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special", meta = (ClampMin = 1))
	int32 SpecialChargeHits = 2;

	/** Daño del especial respecto al ataque pesado. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special", meta = (ClampMin = 0))
	float SpecialDamageMultiplier = 1.3f;

	/** Alcance (barrido / golpe en el suelo) en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special", meta = (ClampMin = 0))
	float SpecialRadius = 320.f;

	/** Ángulo total del barrido en grados (360 = alrededor). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special", meta = (ClampMin = 0, ClampMax = 360))
	float SpecialArcDegrees = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special", meta = (ClampMin = 0))
	float SpecialKnockback = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special", meta = (ClampMin = 0))
	float SpecialPoiseDamage = 45.f;

	/** Proyectiles del abanico (Volley). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special", meta = (ClampMin = 1))
	int32 SpecialProjectiles = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special", meta = (ClampMin = 0))
	float SpecialHitDelay = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special", meta = (ClampMin = 0))
	float SpecialRecovery = 0.9f;

	// --- Bloqueo ----------------------------------------------------------

	/** Daño que para al bloquear (0..1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Block", meta = (ClampMin = 0, ClampMax = 1))
	float BlockDamageReduction = 0.75f;

	// --- Cálculos -------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool MeetsRequirements(const FDreamStatBlock& Stats) const;

	/** Daño final según los stats del portador (arma +0 y sin cera). */
	UFUNCTION(BlueprintPure, Category = "Weapon")
	float CalculateDamage(const FDreamStatBlock& Stats, bool bHeavy) const;

	/**
	 * Golpe completo con mejora y cera: daño de energía y mágico, postura y empuje.
	 * Sin pegatinas ni bonus de stats secundarios (eso lo añade UDreamBuildComponent).
	 */
	UFUNCTION(BlueprintPure, Category = "Weapon")
	FDreamOutgoingHit CalculateHit(const FDreamStatBlock& Stats, bool bHeavy, const FDreamWeaponState& State) const;

	/** Letra de escalado con la cera aplicada. */
	UFUNCTION(BlueprintPure, Category = "Weapon")
	EDreamScalingGrade GetInfusedScalingGrade(EDreamStat Stat, EDreamInfusion Infusion) const;

	/** Fracción del daño que es mágica sin cera: 1 en las mágicas, 0 en las de energía. */
	UFUNCTION(BlueprintPure, Category = "Weapon")
	float GetBaseMagicFraction() const { return WeaponCategory == EDreamWeaponCategory::Magic ? 1.f : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Weapon")
	float GetMeleeArc(bool bHeavy) const { return FMath::Min(MeleeArcDegrees * (bHeavy ? 1.3f : 1.f), 360.f); }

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
