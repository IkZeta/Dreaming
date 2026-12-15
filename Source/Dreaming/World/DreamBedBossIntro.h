#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DreamBedBossIntro.generated.h"

class UBoxComponent;
class UCameraComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class USceneComponent;
class ADreamPlayerCharacter;

/**
 * Primer encuentro con el jefe de la cama (con sus brazos mecánicos).
 * Todavía es pronto para pelear: al entrar en la habitación salta una "cinemática"
 * en la que un brazo agarra a Kroker y lo lanza contra la puerta, sacándolo al pasillo.
 * La puerta se cierra detrás y empieza la exploración de la casa.
 *
 * Mientras no haya modelos ni Sequencer, la escena está hecha por código con formas básicas
 * y una cámara propia. Más adelante se puede sustituir por una Level Sequence.
 */
UCLASS(Blueprintable)
class DREAMING_API ADreamBedBossIntro : public AActor
{
	GENERATED_BODY()

public:
	ADreamBedBossIntro();

	/** Zona que dispara la escena (la entrada de la habitación). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BedBoss")
	TObjectPtr<UBoxComponent> TriggerArea;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BedBoss")
	TObjectPtr<USceneComponent> BedRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BedBoss")
	TObjectPtr<UStaticMeshComponent> BedFrame;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BedBoss")
	TObjectPtr<UStaticMeshComponent> Headboard;

	/** Hombro del brazo que agarra (gira para alcanzar a Kroker). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BedBoss")
	TObjectPtr<USceneComponent> GrabArmPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BedBoss")
	TObjectPtr<UStaticMeshComponent> GrabArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BedBoss")
	TObjectPtr<USceneComponent> GrabHand;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BedBoss")
	TObjectPtr<UStaticMeshComponent> OtherArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BedBoss")
	TObjectPtr<UCameraComponent> SceneCamera;

	/** Hacia dónde sale volando Kroker (la puerta del pasillo), en coordenadas del mundo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BedBoss")
	FVector ThrowTarget = FVector::ZeroVector;

	/** Punto por el que pasa Kroker volando (el centro del hueco de la puerta). Cero = a medio camino. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BedBoss")
	FVector ThrowThrough = FVector::ZeroVector;

	/** Al terminar, Kroker y la cámara quedan mirando a este punto (la primera lucecita). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BedBoss")
	FVector LandingLookAt = FVector::ZeroVector;

	/** Actor que tapa la puerta cuando se cierra de golpe (opcional). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BedBoss")
	TObjectPtr<AActor> DoorBlocker;

	/** Frase del gato misterioso al terminar (admite marcadores de teclas). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BedBoss", meta = (MultiLine = true))
	FText CatLineAfter;

	/** Marca de la partida guardada: la escena ya se vio (al continuar no se repite y la puerta sigue cerrada). */
	static const FName IntroDoneFlag;

	/** Si la partida guardada dice que la escena ya pasó, la deja terminada sin reproducirla. Lo llama la carga. */
	void ApplySavedState();

	UFUNCTION(BlueprintImplementableEvent, Category = "BedBoss")
	void OnIntroStarted();

	UFUNCTION(BlueprintImplementableEvent, Category = "BedBoss")
	void OnIntroFinished();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:
	enum class EIntroPhase : uint8 { Idle, Reach, Lift, Throw, Landing, Done };

	void StartIntro(ADreamPlayerCharacter* Player);
	void FinishIntro();
	void CloseDoor();

	EIntroPhase Phase = EIntroPhase::Idle;
	float PhaseTime = 0.f;
	FVector ThrowStart = FVector::ZeroVector;
	FVector GrabStart = FVector::ZeroVector;
	float StandZ = 0.f;

	/** Modelo de la Cama (si está importado) y su animación de agarrar y lanzar (A_BedBoss_Grab). */
	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> BedMesh;
	bool bBedGrabAnim = false;

	/** Dónde queda Kroker colgando durante el agarre: el hueso de la mano del modelo si lo hay. */
	FVector GetHandHoldLocation() const;

	/** Luces más cerca que esto de la cámara de la escena se atenúan durante la escena. */
	UPROPERTY(EditAnywhere, Category = "BedBoss")
	float NearCameraLightRadius = 450.f;

	UPROPERTY(EditAnywhere, Category = "BedBoss")
	float NearCameraLightScale = 0.2f;

	void DimLightsNearCamera();
	void RestoreDimmedLights();
	TArray<TWeakObjectPtr<class ULocalLightComponent>> DimmedLights;
	TArray<float> DimmedIntensities;
	TWeakObjectPtr<ADreamPlayerCharacter> Victim;
	FRotator ArmRestRotation = FRotator::ZeroRotator;
	FRotator ArmReachRotation = FRotator::ZeroRotator;
};
