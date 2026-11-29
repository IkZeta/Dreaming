#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/DreamInteractable.h"
#include "DreamItemPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class URotatingMovementComponent;
class UDreamWeaponData;
class UDreamPajamaData;

/** Objeto en el suelo que se recoge interactuando: un arma o un pijama. */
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
