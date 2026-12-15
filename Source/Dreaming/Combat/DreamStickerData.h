#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Combat/DreamBuildTypes.h"
#include "DreamStickerData.generated.h"

class UTexture2D;

/**
 * Pegatina: los "anillos" o talismanes de Dreaming. Kroker se las pega en el pijama.
 * Cada una tiene uno o varios efectos (ver EDreamModifier). Hay pocos huecos, así que elegir
 * qué pegatinas llevar es una parte importante de la build.
 *
 * Se crea un DataAsset por pegatina (clic derecho > Miscellaneous > Data Asset > DreamStickerData)
 * o se usan las del catálogo por código (DreamCatalog).
 */
UCLASS(BlueprintType)
class DREAMING_API UDreamStickerData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sticker")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sticker", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sticker")
	TArray<FDreamModifier> Modifiers;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sticker")
	TObjectPtr<UTexture2D> Icon;

	/** Color de la pegatina en los menús mientras no haya iconos. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sticker")
	FLinearColor Tint = FLinearColor(1.f, 0.85f, 0.3f);

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("DreamSticker"), GetFName());
	}
};
