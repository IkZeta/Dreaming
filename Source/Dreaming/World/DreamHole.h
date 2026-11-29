#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DreamHole.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class ADreamCharacterBase;
class ADreamHole;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDreamOnHoleSwallowed, ADreamHole*, Hole, ADreamCharacterBase*, Victim);

/**
 * Agujero formado por las deformaciones del sueño.
 *
 * Cualquier personaje cuyo centro quede dentro del área mientras está abierto
 * atraviesa el suelo y muere al instante, le quede la vida que le quede.
 * Así se puede vencer a enemigos (o jefes acorazados inmunes al daño) empujándolos dentro.
 *
 * Puede estar abierto desde el principio o abrirse/cerrarse en combate (Open/Close),
 * por ejemplo cuando un jefe deforma el sueño.
 */
UCLASS(Blueprintable)
class DREAMING_API ADreamHole : public AActor
{
	GENERATED_BODY()

public:
	ADreamHole();

	/** Zona del agujero. Ajusta su tamaño en el editor. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hole")
	TObjectPtr<UBoxComponent> HoleArea;

	/** Malla o plano visual del agujero (oscuridad, distorsión...). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hole")
	TObjectPtr<UStaticMeshComponent> HoleVisual;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hole")
	bool bStartsOpen = true;

	/** Si es > 0, el agujero se cierra solo tras estos segundos abierto. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hole", meta = (ClampMin = 0))
	float AutoCloseAfter = 0.f;

	/**
	 * Ciclo automático (deformación del sueño que "respira"): si ambos son > 0,
	 * el agujero se abre CycleOpenSeconds y se cierra CycleClosedSeconds en bucle.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hole", meta = (ClampMin = 0))
	float CycleOpenSeconds = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hole", meta = (ClampMin = 0))
	float CycleClosedSeconds = 0.f;

	/** Segundos de caída antes de morir (tiempo para la animación y el grito). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hole", meta = (ClampMin = 0))
	float FallDuration = 1.2f;

	/** Si es false, el jugador no cae (útil para agujeros solo para enemigos). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hole")
	bool bAffectsPlayer = true;

	UFUNCTION(BlueprintCallable, Category = "Hole")
	void Open();

	UFUNCTION(BlueprintCallable, Category = "Hole")
	void Close();

	UFUNCTION(BlueprintPure, Category = "Hole")
	bool IsOpen() const { return bIsOpen; }

	/** ¿Pisar este punto (a la altura de los pies) haría caer por el agujero? La IA lo usa para no tirarse sola. */
	UFUNCTION(BlueprintPure, Category = "Hole")
	bool IsFootOverHole(const FVector& FootLocation) const;

	UPROPERTY(BlueprintAssignable, Category = "Hole")
	FDreamOnHoleSwallowed OnSwallowed;

	/** Para animar la apertura/cierre en Blueprint. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Hole")
	void OnOpenStateChanged(bool bNowOpen);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	bool IsInsideHole(const FVector& WorldLocation) const;

	void CycleStep();

	bool bIsOpen = false;
	FTimerHandle AutoCloseTimer;
	FTimerHandle CycleTimer;
};
