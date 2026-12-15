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

	/**
	 * Tapa del agujero cerrado (SM_DreamHole_Lid, con su costura que brilla). Solo se ve en los agujeros
	 * que pueden cerrarse y tiembla antes de abrirse para avisar.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hole")
	TObjectPtr<UStaticMeshComponent> LidVisual;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hole")
	bool bShowLidWhenClosed = true;

	/**
	 * Altura de la tapa respecto al actor. Si es negativa se busca sola: el suelo bajo el centro del agujero o,
	 * si no hay suelo, 50 uu por debajo de la parte de arriba de la caja.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hole")
	float LidRelativeZ = -1.f;

	/**
	 * Aviso antes de abrirse en plena partida: la tapa tiembla y la costura brilla estos segundos y
	 * todavía no se cae. Así el jugador puede apartarse. 0 = se abre de golpe.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hole", meta = (ClampMin = 0))
	float OpenWarningSeconds = 1.f;

	/**
	 * Para la partida guardada: si tiene id y se sella (Seal), sigue cerrado al cargar.
	 * Útil para agujeros que se cierran al vencer a un jefe o al abrir un atajo.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hole")
	FName PersistentId;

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

	/** Avisando de que se va a abrir (la tapa tiembla). Todavía no se cae. */
	UFUNCTION(BlueprintPure, Category = "Hole")
	bool IsAboutToOpen() const { return bOpeningWarning; }

	/** Lo cierra para siempre (deja de abrirse en ciclo) y, si tiene PersistentId, lo apunta en la partida. */
	UFUNCTION(BlueprintCallable, Category = "Hole")
	void Seal();

	UFUNCTION(BlueprintPure, Category = "Hole")
	bool IsSealed() const { return bSealed; }

	/** Aplica lo que diga la partida guardada (sellado o no). Lo llama UDreamSaveSubsystem al cargar. */
	void ApplySavedState();

	/** ¿Pisar este punto (a la altura de los pies) haría caer por el agujero? La IA lo usa para no tirarse sola. */
	UFUNCTION(BlueprintPure, Category = "Hole")
	bool IsFootOverHole(const FVector& FootLocation) const;

	UPROPERTY(BlueprintAssignable, Category = "Hole")
	FDreamOnHoleSwallowed OnSwallowed;

	/** Para animar la apertura/cierre en Blueprint. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Hole")
	void OnOpenStateChanged(bool bNowOpen);

	/** Empieza el aviso de apertura (sonido de tela que se rasga, brillo de la costura...). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Hole")
	void OnOpenWarning();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	bool IsInsideHole(const FVector& WorldLocation) const;

	void CycleStep();
	void FinishOpen();
	void SetupLid();
	void UpdateLid(float DeltaSeconds);
	bool CanEverClose() const;
	FName GetSealedFlag() const;

	bool bIsOpen = false;
	bool bOpeningWarning = false;
	bool bSealed = false;
	bool bReady = false;
	float WarningElapsed = 0.f;
	FVector LidBaseLocation = FVector::ZeroVector;
	FTimerHandle AutoCloseTimer;
	FTimerHandle CycleTimer;
	FTimerHandle WarningTimer;
};
