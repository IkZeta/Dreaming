#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DreamingGameMode.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDreamOnWorldReset);

UCLASS()
class DREAMING_API ADreamingGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ADreamingGameMode();

	/**
	 * Se lanza al descansar en una lucecita o al reaparecer tras morir.
	 * Los enemigos se suscriben para volver a su sitio con la vida llena.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Dreaming")
	FDreamOnWorldReset OnWorldReset;

	UFUNCTION(BlueprintCallable, Category = "Dreaming")
	void ResetWorld();
};
