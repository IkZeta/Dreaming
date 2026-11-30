#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/DreamInteractable.h"
#include "DreamLadder.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class USceneComponent;
class ADreamPlayerCharacter;

/**
 * Escalera de mano (como la del desván). Se interactúa abajo para subir o arriba para bajar,
 * y Kroker sube o baja solo, sin control, hasta salir por el otro extremo.
 *
 * El actor se coloca al pie de la escalera. Su +X apunta hacia la escalera desde donde se
 * sube (el que trepa la mira de frente) y arriba se sale hacia +X, al suelo de encima.
 */
UCLASS(Blueprintable)
class DREAMING_API ADreamLadder : public AActor, public IDreamInteractable
{
	GENERATED_BODY()

public:
	ADreamLadder();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ladder")
	TObjectPtr<USceneComponent> Base;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ladder")
	TObjectPtr<UBoxComponent> BottomArea;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ladder")
	TObjectPtr<UBoxComponent> TopArea;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ladder")
	TObjectPtr<USceneComponent> VisualRoot;

	/** Altura que salva la escalera (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder")
	float Height = 400.f;

	/** Velocidad de subida/bajada (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder")
	float ClimbSpeed = 220.f;

	/** Separación entre la escalera y el que trepa. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder")
	float ClimbOffset = 45.f;

	/** Dónde se queda al bajar (delante de la escalera) y al subir (sobre el suelo de arriba). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder")
	float BottomExitDistance = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder")
	float TopExitDistance = 90.f;

	virtual void Interact_Implementation(ADreamPlayerCharacter* Player) override;
	virtual FText GetInteractionPrompt_Implementation() const override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Ladder")
	void OnClimbStarted(bool bGoingUp);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	bool IsPlayerAtTop(const ADreamPlayerCharacter* Player) const;
	void BuildPlaceholderVisual();
	void FinishClimb();

	TWeakObjectPtr<ADreamPlayerCharacter> Climber;
	TArray<FVector> Path;
	TArray<float> SegmentTimes;
	int32 Segment = 0;
	float SegmentElapsed = 0.f;
};
