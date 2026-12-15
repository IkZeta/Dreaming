#pragma once

#include "CoreMinimal.h"
#include "Core/DreamTestArenaGameMode.h"
#include "DreamEnemyArenaGameMode.generated.h"

/**
 * Arena para probar la IA de los enemigos y de la Cama, generada por código (como la arena de pruebas).
 * En World Settings pon DreamEnemyArenaGameMode como GameMode Override y dale a Play.
 *
 * De oeste a este: inicio con lucecita, manada de Foox, Matón junto a un agujero, Armatoste junto a otro
 * y, al fondo, la habitación de la Cama con cuatro agujeros cerrados que abre al deformar el sueño.
 */
UCLASS()
class DREAMING_API ADreamEnemyArenaGameMode : public ADreamTestArenaGameMode
{
	GENERATED_BODY()

protected:
	virtual void BuildGeometry() override;
	virtual void SpawnGameplayActors() override;
};
