#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DreamRealityPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;

/**
 * Realidad fragmentada perdida al morir.
 * Se queda donde caíste; si vuelves a morir antes de recogerla, se pierde para siempre.
 */
UCLASS(Blueprintable)
class DREAMING_API ADreamRealityPickup : public AActor
{
	GENERATED_BODY()

public:
	ADreamRealityPickup();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Reality")
	TObjectPtr<USphereComponent> PickupArea;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Reality")
	TObjectPtr<UStaticMeshComponent> Visual;

	UPROPERTY(BlueprintReadOnly, Category = "Reality")
	int32 Amount = 0;

	UFUNCTION(BlueprintImplementableEvent, Category = "Reality")
	void OnCollected();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
