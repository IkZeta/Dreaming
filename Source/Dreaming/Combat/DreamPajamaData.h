#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Combat/DreamBuildTypes.h"
#include "DreamPajamaData.generated.h"

/**
 * Pijama: la "armadura" de Dreaming. Kroker consigue el primero en el desván, al empezar el juego.
 * Se crea un DataAsset por pijama en el editor.
 */
UCLASS(BlueprintType)
class DREAMING_API UDreamPajamaData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pajama")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pajama", meta = (MultiLine = true))
	FText Description;

	/** Fracción del daño que absorbe (0.15 = recibe un 15 % menos). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pajama", meta = (ClampMin = 0, ClampMax = 0.9))
	float DamageReduction = 0.1f;

	/** Postura extra: aguanta más golpes antes de que le rompan la guardia y lo empujen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pajama", meta = (ClampMin = 0))
	float PoiseBonus = 0.f;

	/** Resistencia extra al empuje (se suma a la del personaje, hasta 1). Clave cerca de los agujeros. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pajama", meta = (ClampMin = 0, ClampMax = 1))
	float KnockbackResistanceBonus = 0.f;

	/** Peso para la carga del equipo. Rayas 4, dinosaurio 9, astronauta 15... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pajama", meta = (ClampMin = 0))
	float Weight = 4.f;

	/**
	 * Efectos extra del pijama: absorción de energía o de magia, regeneración, empuje...
	 * Se suman a los de las pegatinas (ver EDreamModifier).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pajama")
	TArray<FDreamModifier> Modifiers;

	/** Color del cuerpo provisional mientras no haya modelos. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pajama")
	FLinearColor PlaceholderTint = FLinearColor(0.6f, 0.7f, 0.95f);

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("DreamPajama"), GetFName());
	}
};
