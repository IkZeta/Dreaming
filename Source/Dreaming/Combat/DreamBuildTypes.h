#pragma once

#include "CoreMinimal.h"
#include "Core/DreamTypes.h"
#include "DreamBuildTypes.generated.h"

class ADreamCharacterBase;

/**
 * Tipos de daño. Las armas de energía (bate, almohada...) hacen daño de Energía y las mágicas (libro,
 * pistola de dedos...) daño Mágico. Con las ceras de colores un arma puede repartir su daño entre los dos.
 * Pijamas, pegatinas y enemigos tienen defensas distintas para cada tipo.
 */
UENUM(BlueprintType)
enum class EDreamDamageType : uint8
{
	Energy	UMETA(DisplayName = "Energy"),
	Magic	UMETA(DisplayName = "Magic")
};

/**
 * Afinidad del arma (la "infusión" del género). En Dreaming se pinta el arma con una cera de color.
 * Cambia el escalado, el reparto de daño y el empuje. Ver DreamBuild::GetInfusionRules.
 */
UENUM(BlueprintType)
enum class EDreamInfusion : uint8
{
	/** Tal cual sale de la caja. */
	Standard	UMETA(DisplayName = "Standard"),
	/** Cera roja: todo a Fuerza, empuja algo más. */
	Heavy		UMETA(DisplayName = "Heavy"),
	/** Cera amarilla: todo a Destreza y algo más rápida. */
	Quick		UMETA(DisplayName = "Quick"),
	/** Cera morada: la mitad del daño pasa a ser mágico y escala con Imaginación. */
	Dreamy		UMETA(DisplayName = "Dreamy"),
	/** Cera azul: escala con Lucidez y cada golpe devuelve algo de lucidez. */
	Lucid		UMETA(DisplayName = "Lucid"),
	/** Cera verde: menos daño, mucho más empuje y daño a la postura. Para tirar enemigos a los agujeros. */
	Pushy		UMETA(DisplayName = "Pushy"),
	MAX			UMETA(Hidden)
};

/**
 * Efectos de pegatinas, pijamas y afinidades. Todos son aditivos entre sí:
 * dos pegatinas de +12 % de daño de energía dan +24 %.
 * Los "Pct" son fracciones (0.12 = +12 %); el resto son valores planos.
 */
UENUM(BlueprintType)
enum class EDreamModifier : uint8
{
	EnergyDamagePct			UMETA(DisplayName = "Energy damage %"),
	MagicDamagePct			UMETA(DisplayName = "Magic damage %"),
	AllDamagePct			UMETA(DisplayName = "All damage %"),
	/** Daño recibido (+0.2 = recibe un 20 % más). */
	DamageTakenPct			UMETA(DisplayName = "Damage taken %"),
	EnergyAbsorption		UMETA(DisplayName = "Energy absorption"),
	MagicAbsorption			UMETA(DisplayName = "Magic absorption"),
	KnockbackPct			UMETA(DisplayName = "Knockback %"),
	KnockbackResistance		UMETA(DisplayName = "Knockback resistance"),
	PoiseDamagePct			UMETA(DisplayName = "Poise damage %"),
	MaxPoise				UMETA(DisplayName = "Max poise"),
	MaxHealthPct			UMETA(DisplayName = "Max health %"),
	MaxStaminaPct			UMETA(DisplayName = "Max stamina %"),
	MaxLucidityPct			UMETA(DisplayName = "Max lucidity %"),
	StaminaRegenPct			UMETA(DisplayName = "Stamina regen %"),
	/** Lucidez por segundo. */
	LucidityRegen			UMETA(DisplayName = "Lucidity regen"),
	/** Lucidez que devuelve cada golpe acertado. */
	LucidityOnHit			UMETA(DisplayName = "Lucidity on hit"),
	EquipLoad				UMETA(DisplayName = "Equip load"),
	/** Segundos extra de invulnerabilidad en la voltereta. */
	DodgeInvulnerability	UMETA(DisplayName = "Dodge invulnerability"),
	/** Se suma al multiplicador del contraataque tras un parry (3 -> 3.5). */
	RiposteDamage			UMETA(DisplayName = "Riposte damage"),
	/** Golpes menos para cargar el especial (mínimo 1). */
	SpecialChargeHits		UMETA(DisplayName = "Special charge hits"),
	SpecialDamagePct		UMETA(DisplayName = "Special damage %"),
	EyeDropHealPct			UMETA(DisplayName = "Eye drops heal %"),
	/** Se suma al daño que para el bloqueo (0.1 = para un 10 % más). */
	BlockReduction			UMETA(DisplayName = "Block reduction"),
	AttackSpeedPct			UMETA(DisplayName = "Attack speed %"),
	StaminaCostPct			UMETA(DisplayName = "Stamina cost %"),
	LucidityCostPct			UMETA(DisplayName = "Lucidity cost %"),
	MAX						UMETA(Hidden)
};

/** Un efecto con su valor. */
USTRUCT(BlueprintType)
struct DREAMING_API FDreamModifier
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier")
	EDreamModifier Type = EDreamModifier::EnergyDamagePct;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier")
	float Value = 0.f;

	FDreamModifier() = default;
	FDreamModifier(EDreamModifier InType, float InValue) : Type(InType), Value(InValue) {}
};

/** Lo que el jugador ha hecho con cada arma: nivel de mejora y cera. Se guarda en la partida. */
USTRUCT(BlueprintType)
struct DREAMING_API FDreamWeaponState
{
	GENERATED_BODY()

	/** +0 a +10. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Weapon", meta = (ClampMin = 0, ClampMax = 10))
	int32 UpgradeLevel = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Weapon")
	EDreamInfusion Infusion = EDreamInfusion::Standard;
};

/** Carga del equipo respecto a la máxima. Cambia la voltereta, como en el resto del género. */
UENUM(BlueprintType)
enum class EDreamEquipLoad : uint8
{
	/** Hasta el 30 %: voltereta normal. */
	Light		UMETA(DisplayName = "Light"),
	/** Hasta el 70 %: algo más corta. */
	Medium		UMETA(DisplayName = "Medium"),
	/** Hasta el 100 %: voltereta lenta y corta, con menos invulnerabilidad. */
	Heavy		UMETA(DisplayName = "Heavy"),
	/** Más del 100 %: apenas un tropiezo. */
	Overloaded	UMETA(DisplayName = "Overloaded")
};

/**
 * Golpe listo para salir: daño por tipo, postura y empuje.
 * Se resuelve contra las defensas del que lo recibe con ResolveDamageAgainst.
 */
USTRUCT(BlueprintType)
struct DREAMING_API FDreamOutgoingHit
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Hit")
	float EnergyDamage = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "Hit")
	float MagicDamage = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "Hit")
	float PoiseDamage = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "Hit")
	float Knockback = 0.f;

	/** Lucidez que recupera el atacante si acierta (cera azul, pegatina de la nube...). */
	UPROPERTY(BlueprintReadWrite, Category = "Hit")
	float LucidityOnHit = 0.f;

	float GetTotalDamage() const { return EnergyDamage + MagicDamage; }

	/** Multiplica daño, postura y empuje a la vez (especiales, contraataques...). */
	void Scale(float DamageMult, float PoiseMult, float KnockbackMult)
	{
		EnergyDamage *= DamageMult;
		MagicDamage *= DamageMult;
		PoiseDamage *= PoiseMult;
		Knockback *= KnockbackMult;
	}

	/** Daño final contra Target, aplicando su absorción de energía y de magia. */
	float ResolveDamageAgainst(const ADreamCharacterBase* Target) const;
};

/** Reglas de cada cera. */
struct FDreamInfusionRules
{
	float BaseDamageMult = 1.f;
	/** Fracción mínima de daño mágico (-1 = la del arma). */
	float MinMagicFraction = -1.f;
	/** Pasos de letra que sube o baja cada stat (índice = EDreamStat). */
	int32 GradeShift[static_cast<int32>(EDreamStat::MAX)] = { 0, 0, 0, 0, 0, 0 };
	float KnockbackMult = 1.f;
	float PoiseMult = 1.f;
	float AttackSpeedBonus = 0.f;
	float LucidityOnHit = 0.f;
};

namespace DreamBuild
{
	constexpr int32 MaxUpgradeLevel = 10;

	DREAMING_API const FDreamInfusionRules& GetInfusionRules(EDreamInfusion Infusion);

	/** Sube o baja una letra de escalado. Bajar desde E la quita; subir desde None da E. */
	DREAMING_API EDreamScalingGrade ShiftGrade(EDreamScalingGrade Grade, int32 Steps);

	/** Coste en realidad fragmentada de pasar de +Level a +Level+1. */
	DREAMING_API int32 GetUpgradeCost(int32 CurrentLevel);

	/** Coste de pintar un arma con una cera (cambiarla a Normal es gratis). */
	DREAMING_API int32 GetInfusionCost(EDreamInfusion Infusion);

	/** Multiplicadores de la mejora sobre el daño base y sobre el escalado. */
	inline float UpgradeBaseMultiplier(int32 Level) { return 1.f + 0.06f * FMath::Clamp(Level, 0, MaxUpgradeLevel); }
	inline float UpgradeScalingMultiplier(int32 Level) { return 1.f + 0.03f * FMath::Clamp(Level, 0, MaxUpgradeLevel); }

	/** Carga: proporción de la máxima. */
	DREAMING_API EDreamEquipLoad GetLoadClass(float Load, float MaxLoad);

	DREAMING_API FText GetInfusionDisplayName(EDreamInfusion Infusion);
	DREAMING_API FText GetInfusionDescription(EDreamInfusion Infusion);
	DREAMING_API FText GetModifierDisplayName(EDreamModifier Modifier);
	DREAMING_API FText GetEquipLoadDisplayName(EDreamEquipLoad LoadClass);
	DREAMING_API FText GetGradeLetter(EDreamScalingGrade Grade);

	/** "+12 % daño de energía", "+0.20 resistencia al empuje"... para la UI. */
	DREAMING_API FText FormatModifier(const FDreamModifier& Modifier);

	/** Si el modificador se muestra como porcentaje. */
	DREAMING_API bool IsPercentModifier(EDreamModifier Modifier);
}
