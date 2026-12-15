#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DreamRealityPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;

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

	/** Brillo que late para que la mancha se vea de lejos (lo que brilla es lo que importa). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Reality")
	TObjectPtr<UPointLightComponent> Glow;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reality")
	float GlowIntensity = 900.f;

	/** Latidos por segundo del brillo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reality")
	float PulseRate = 0.8f;

	UPROPERTY(BlueprintReadOnly, Category = "Reality")
	int32 Amount = 0;

	UFUNCTION(BlueprintImplementableEvent, Category = "Reality")
	void OnCollected();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
