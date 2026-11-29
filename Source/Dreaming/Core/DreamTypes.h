#pragma once

#include "CoreMinimal.h"
#include "DreamTypes.generated.h"

/** Stats del personaje. Los nombres visibles se localizan (es/en). */
UENUM(BlueprintType)
enum class EDreamStat : uint8
{
	Vitality	UMETA(DisplayName = "Vitality"),	// Vida máxima
	Endurance	UMETA(DisplayName = "Endurance"),	// Estamina máxima
	Strength	UMETA(DisplayName = "Strength"),	// Escalado de armas de energía pesadas
	Dexterity	UMETA(DisplayName = "Dexterity"),	// Escalado de armas de energía rápidas
	Imagination	UMETA(DisplayName = "Imagination"),	// Escalado de armas mágicas
	Lucidity	UMETA(DisplayName = "Lucidity"),	// Puntos de lucidez (maná) y resistencia mental
	MAX			UMETA(Hidden)
};

/** Familias de armas: mágicas (libro, pistola de dedos...) o de energía (bate, almohada...). */
UENUM(BlueprintType)
enum class EDreamWeaponCategory : uint8
{
	Energy	UMETA(DisplayName = "Energy"),
	Magic	UMETA(DisplayName = "Magic")
};

/** Letra de escalado de un arma con un stat. */
UENUM(BlueprintType)
enum class EDreamScalingGrade : uint8
{
	None, E, D, C, B, A, S
};

/** Cómo ha muerto un personaje. Caer en un agujero del sueño mata al instante. */
UENUM(BlueprintType)
enum class EDreamDeathCause : uint8
{
	Damage		UMETA(DisplayName = "Damage"),
	DreamHole	UMETA(DisplayName = "Dream Hole"),
	OutOfWorld	UMETA(DisplayName = "Out Of World")
};

/** Bloque de stats. Se guarda tal cual en la partida. */
USTRUCT(BlueprintType)
struct FDreamStatBlock
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, meta = (ClampMin = 1, ClampMax = 99))
	int32 Vitality = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, meta = (ClampMin = 1, ClampMax = 99))
	int32 Endurance = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, meta = (ClampMin = 1, ClampMax = 99))
	int32 Strength = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, meta = (ClampMin = 1, ClampMax = 99))
	int32 Dexterity = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, meta = (ClampMin = 1, ClampMax = 99))
	int32 Imagination = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, meta = (ClampMin = 1, ClampMax = 99))
	int32 Lucidity = 10;

	int32 Get(EDreamStat Stat) const
	{
		switch (Stat)
		{
		case EDreamStat::Vitality:		return Vitality;
		case EDreamStat::Endurance:		return Endurance;
		case EDreamStat::Strength:		return Strength;
		case EDreamStat::Dexterity:		return Dexterity;
		case EDreamStat::Imagination:	return Imagination;
		case EDreamStat::Lucidity:		return Lucidity;
		default:						return 0;
		}
	}

	int32* GetMutable(EDreamStat Stat)
	{
		switch (Stat)
		{
		case EDreamStat::Vitality:		return &Vitality;
		case EDreamStat::Endurance:		return &Endurance;
		case EDreamStat::Strength:		return &Strength;
		case EDreamStat::Dexterity:		return &Dexterity;
		case EDreamStat::Imagination:	return &Imagination;
		case EDreamStat::Lucidity:		return &Lucidity;
		default:						return nullptr;
		}
	}
};

namespace DreamStats
{
	constexpr int32 MaxStatValue = 99;

	/** Multiplicador de cada letra de escalado. */
	inline float GradeMultiplier(EDreamScalingGrade Grade)
	{
		switch (Grade)
		{
		case EDreamScalingGrade::E: return 0.25f;
		case EDreamScalingGrade::D: return 0.5f;
		case EDreamScalingGrade::C: return 0.8f;
		case EDreamScalingGrade::B: return 1.1f;
		case EDreamScalingGrade::A: return 1.4f;
		case EDreamScalingGrade::S: return 1.8f;
		default:                    return 0.f;
		}
	}

	/** Curva con rendimientos decrecientes (0 -> 0, 40 -> ~0.63, 99 -> ~0.92). */
	inline float StatCurve(int32 StatValue)
	{
		return 1.f - FMath::Exp(-static_cast<float>(FMath::Max(StatValue, 0)) / 40.f);
	}

	/** Valor con "soft cap": crece rápido hasta SoftCap y luego más lento. */
	inline float SoftCapped(int32 StatValue, int32 SoftCap, float PerPointBefore, float PerPointAfter)
	{
		const int32 Before = FMath::Min(StatValue, SoftCap);
		const int32 After = FMath::Max(StatValue - SoftCap, 0);
		return Before * PerPointBefore + After * PerPointAfter;
	}

	/** Localización de los nombres de stats para la UI. */
	DREAMING_API FText GetStatDisplayName(EDreamStat Stat);
}
