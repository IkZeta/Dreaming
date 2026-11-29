#pragma once

#include "CoreMinimal.h"
#include "Core/DreamTestArenaGameMode.h"
#include "DreamAtticGameMode.generated.h"

class ADreamEnemyCharacter;

/**
 * Inicio del juego y tutorial, generado por código hasta que haya modelos y mapas:
 *
 * El desván es un pasillo largo y estrecho (72 m x 6 m) para que el tutorial sea lineal:
 * 1. Kroker despierta tirado en el desván.
 * 2. El gato misterioso le guía: recoge el bate y su primer pijama.
 * 3. Primeros enemigos: dos tandas de Foox flojos.
 * 4. Un Matón al final: el tutorial enseña a tirarlo por un agujero en vez de quitarle toda la vida.
 * 5. Al bajar las escaleras, la habitación con el jefe de la cama: escena en la que un brazo
 *    mecánico agarra a Kroker y lo lanza contra la puerta, al pasillo, delante de la primera lucecita.
 *    Empieza la exploración de la casa.
 *
 * Si el mapa ya trae la geometría (p. ej. L_Desvan con los modelos de Blender), basta con poner este GameMode
 * en World Settings: en los mapas cuyo nombre empieza por "L_" no se genera geometría ni luces, solo la parte
 * jugable. bBuildProceduralGeometry permite forzarlo también desde un Blueprint hijo.
 */
UCLASS()
class DREAMING_API ADreamAtticGameMode : public ADreamTestArenaGameMode
{
	GENERATED_BODY()

public:
	ADreamAtticGameMode();

	/** Construir suelo, paredes y luces por código. Desmárcalo en un mapa que ya tenga la geometría. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attic")
	bool bBuildProceduralGeometry = true;

protected:
	virtual void SetPlayerDefaults(APawn* PlayerPawn) override;
	virtual void BuildGeometry() override;
	virtual void SpawnGameplayActors() override;

private:
	ADreamEnemyCharacter* SpawnFoox(const FVector& Location, float Yaw);
	ADreamEnemyCharacter* SpawnBully(const FVector& Location, float Yaw);
	void SpawnCatLine(const FVector& Location, const FText& InLine, const FVector& Extent = FVector(150.f, 600.f, 250.f));

	UPROPERTY()
	TObjectPtr<AActor> DoorBlockerActor;
};
