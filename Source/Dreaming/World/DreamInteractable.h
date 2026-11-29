#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "DreamInteractable.generated.h"

class ADreamPlayerCharacter;

UINTERFACE(MinimalAPI, Blueprintable)
class UDreamInteractable : public UInterface
{
	GENERATED_BODY()
};

/** Cualquier cosa con la que el jugador pueda interactuar (lucecitas, puertas, objetos...). */
class DREAMING_API IDreamInteractable
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Dreaming|Interaction")
	void Interact(ADreamPlayerCharacter* Player);

	/** Texto del aviso en pantalla, ya localizado (ej: "Descansar" / "Rest"). */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Dreaming|Interaction")
	FText GetInteractionPrompt() const;
};
