#pragma once

#include "CoreMinimal.h"
#include "Core/DreamTestArenaGameMode.h"
#include "DreamAtticGameMode.generated.h"

class ADreamEnemyCharacter;

/**
 * Inicio del juego y tutorial, generado por código hasta que haya modelos y mapas:
 *
 * 1. Kroker despierta tirado en mitad del desván.
 * 2. El gato misterioso le guía: recoge el bate y su primer pijama.
 * 3. Primeros enemigos: unos Foox flojos. Primera lucecita de enchufe.
 * 4. Un Matón al final: el tutorial enseña a tirarlo por un agujero en vez de quitarle toda la vida.
 * 5. Al bajar las escaleras, la habitación con el jefe de la cama: escena en la que un brazo
 *    mecánico agarra a Kroker y lo lanza contra la puerta, al pasillo. Empieza la exploración de la casa.
 */
UCLASS()
class DREAMING_API ADreamAtticGameMode : public ADreamTestArenaGameMode
{
	GENERATED_BODY()

public:
	ADreamAtticGameMode();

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
