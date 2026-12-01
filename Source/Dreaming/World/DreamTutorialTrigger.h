#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DreamTutorialTrigger.generated.h"

class UBoxComponent;
class ADreamPlayerCharacter;
class UStaticMeshComponent;
class USceneComponent;

/**
 * Zona de tutorial: al entrar, el gato misterioso aparece y dice una frase.
 *
 * El texto admite marcadores que se sustituyen por la tecla del dispositivo en uso
 * (teclado/ratón o mando): {Move} {Look} {Attack} {Heavy} {Dodge} {Interact}
 * {Heal} {LockOn} {Switch} {Block} {Special}.
 */
UCLASS(Blueprintable)
class DREAMING_API ADreamTutorialTrigger : public AActor
{
	GENERATED_BODY()

public:
	ADreamTutorialTrigger();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tutorial")
	TObjectPtr<UBoxComponent> TriggerArea;

	/** Dónde se sienta el gato (relativo a la zona). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tutorial")
	TObjectPtr<USceneComponent> CatSpot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tutorial")
	TObjectPtr<UStaticMeshComponent> CatBody;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tutorial")
	TObjectPtr<UStaticMeshComponent> CatHead;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tutorial")
	TObjectPtr<UStaticMeshComponent> CatEarLeft;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tutorial")
	TObjectPtr<UStaticMeshComponent> CatEarRight;

	/** Lo que dice el gato. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial", meta = (MultiLine = true))
	FText Line;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	float Duration = 7.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	bool bShowCat = true;

	/** A qué distancia delante de Kroker aparece el gato. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	float CatDistance = 230.f;

	/** Desplazamiento lateral (positivo = a la derecha de Kroker), para que no tape el camino. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	float CatSideOffset = 70.f;

	UFUNCTION(BlueprintImplementableEvent, Category = "Tutorial")
	void OnCatAppeared();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:
	void SetCatVisible(bool bVisible);
	void HideCat();
	void PlaceCatNear(const ADreamPlayerCharacter* Player);
	void FaceCatTo(const FVector& Location);

	TWeakObjectPtr<ADreamPlayerCharacter> WatchedPlayer;

	bool bTriggered = false;
	FTimerHandle HideCatTimer;
};
