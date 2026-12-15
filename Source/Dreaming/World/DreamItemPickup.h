#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/DreamInteractable.h"
#include "Combat/DreamBuildTypes.h"
#include "DreamItemPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class URotatingMovementComponent;
class UDreamWeaponData;
class UDreamPajamaData;
class UDreamStickerData;

/** Objeto en el suelo que se recoge interactuando: un arma, un pijama, una pegatina o una cera de color. */
UCLASS(Blueprintable)
class DREAMING_API ADreamItemPickup : public AActor, public IDreamInteractable
{
	GENERATED_BODY()

public:
	ADreamItemPickup();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pickup")
	TObjectPtr<USphereComponent> InteractionArea;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pickup")
	TObjectPtr<UStaticMeshComponent> Visual;

	/** Arma que da (y equipa) al recogerlo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	TObjectPtr<UDreamWeaponData> Weapon;

	/** Pijama que da (y se pone) al recogerlo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	TObjectPtr<UDreamPajamaData> Pajama;

	/** Pegatina que da al recogerla (se guarda en el álbum; se pega desde Equipo en la lucecita). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	TObjectPtr<UDreamStickerData> Sticker;

	/** Cera de color que desbloquea (Standard = ninguna). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	EDreamInfusion Crayon = EDreamInfusion::Standard;

	virtual void Interact_Implementation(ADreamPlayerCharacter* Player) override;
	virtual FText GetInteractionPrompt_Implementation() const override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Pickup")
	void OnPickedUp(ADreamPlayerCharacter* Player);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	float BobTime = 0.f;
	FVector VisualBaseLocation = FVector::ZeroVector;
};
