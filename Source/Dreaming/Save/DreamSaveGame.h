#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Core/DreamTypes.h"
#include "DreamSaveGame.generated.h"

/**
 * Partida guardada de Dreaming. La rellena y la aplica UDreamSaveSubsystem.
 *
 * Guarda lo que define el progreso de Kroker: stats y nivel, la realidad fragmentada que lleva encima,
 * la mancha que dejó al morir, las lucecitas encendidas, en cuál reaparece, el equipo y las
 * "marcas del mundo" (jefes vencidos, agujeros sellados, atajos abiertos...).
 */
UCLASS()
class DREAMING_API UDreamSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** Sube si cambia el formato, para poder migrar partidas viejas. */
	static constexpr int32 CurrentVersion = 1;

	UPROPERTY(SaveGame)
	int32 SaveVersion = CurrentVersion;

	UPROPERTY(SaveGame)
	FDateTime SavedAt;

	/** Mapa en el que se guardó (sin el prefijo de PIE). */
	UPROPERTY(SaveGame)
	FString MapName;

	// --- Kroker -------------------------------------------------------------

	UPROPERTY(SaveGame)
	FDreamStatBlock Stats;

	UPROPERTY(SaveGame)
	int32 Level = 1;

	UPROPERTY(SaveGame)
	int32 Reality = 0;

	UPROPERTY(SaveGame)
	bool bHasEyeDrops = false;

	UPROPERTY(SaveGame)
	int32 MaxEyeDropCharges = 3;

	/** Armas que lleva (ruta del asset, o "transient:<Nombre>" para las creadas por código). */
	UPROPERTY(SaveGame)
	TArray<FString> WeaponIds;

	UPROPERTY(SaveGame)
	int32 EquippedWeaponIndex = INDEX_NONE;

	UPROPERTY(SaveGame)
	FString PajamaId;

	// --- Lucecitas ------------------------------------------------------------

	/** Ids (ADreamNightLight::GetLightId) de todas las lucecitas encendidas alguna vez. */
	UPROPERTY(SaveGame)
	TSet<FName> LitNightLights;

	/** Lucecita en la que se descansó por última vez: ahí se reaparece y ahí se continúa. */
	UPROPERTY(SaveGame)
	FName RespawnNightLight;

	// --- Mancha de realidad ---------------------------------------------------

	UPROPERTY(SaveGame)
	bool bHasDroppedReality = false;

	UPROPERTY(SaveGame)
	FString DroppedRealityMap;

	UPROPERTY(SaveGame)
	FVector DroppedRealityLocation = FVector::ZeroVector;

	UPROPERTY(SaveGame)
	int32 DroppedRealityAmount = 0;

	// --- Mundo ----------------------------------------------------------------

	/** Marcas de progreso del mundo: "Boss.Bed.Defeated", "Hole.<Id>.Sealed", "Attic.BedBossIntroDone"... */
	UPROPERTY(SaveGame)
	TSet<FName> WorldFlags;
};
