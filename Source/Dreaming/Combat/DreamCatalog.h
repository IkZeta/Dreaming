#pragma once

#include "CoreMinimal.h"

class UDreamPajamaData;
class UDreamStickerData;
class UDreamWeaponData;
class UStaticMesh;

/** Formas básicas para las armas mientras no haya modelos. */
struct FDreamCatalogMeshes
{
	UStaticMesh* Cube = nullptr;
	UStaticMesh* Cylinder = nullptr;
	UStaticMesh* Cone = nullptr;
	UStaticMesh* Sphere = nullptr;
};

/**
 * Catálogo de armas, pegatinas y pijamas definidos por código, para probar builds sin crear assets.
 * Los valores son los del documento de diseño (docs/BUILDS.md). Cuando existan los DataAssets en el
 * editor, estos sirven de referencia para rellenarlos.
 *
 * Las 4 armas iniciales (bate, almohada, libro y pistola de dedos) se siguen creando en
 * ADreamTestArenaGameMode::CreateTestWeapons; aquí están las demás.
 */
namespace DreamCatalog
{
	/** Armas nuevas: peluche-maza, regla, zapatilla, espada de cartón, varita, pompero y linterna. */
	DREAMING_API void CreateExtraWeapons(UObject* Outer, const FDreamCatalogMeshes& Meshes, TArray<UDreamWeaponData*>& OutWeapons);

	/** Todas las pegatinas. */
	DREAMING_API void CreateStickers(UObject* Outer, TArray<UDreamStickerData*>& OutStickers);

	/** Pijamas además del de rayas: dinosaurio, astronauta, superhéroe y bata del abuelo. */
	DREAMING_API void CreateExtraPajamas(UObject* Outer, TArray<UDreamPajamaData*>& OutPajamas);
}
