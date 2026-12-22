#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "DreamAnimInstance.generated.h"

class UAnimSequence;

/** Animaciones que entiende UDreamAnimInstance. Cada una es un asset A_<Personaje>_<Nombre>. */
UENUM(BlueprintType)
enum class EDreamAnim : uint8
{
	Idle,
	Walk,
	Run,
	AttackLight,
	AttackHeavy,
	CastLight,
	CastHeavy,
	Roll,
	Backstep,
	Hit,
	Death,
	Drink,
	SitDown,
	SitIdle,
	StandUp,
	FallHole,
	Talk,
	/** Especiales de arma: barrido (bate), golpe al suelo (almohada) y conjuro (libro, pistola de dedos). */
	SpecialSweep,
	SpecialSlam,
	SpecialCast,
	/** Guardia levantada (en bucle) y parry. */
	BlockIdle,
	Parry,
	/** Subir o bajar una escalera de mano (en bucle). */
	ClimbLadder,
	/** El gato sale de su nube / se mete en ella. */
	Appear,
	Vanish,
	/** Agarrar con un brazo (la Cama: estira la pinza, levanta y lanza). */
	Grab,
	/** Pose de un solo fotograma con el puño derecho cerrado: se pone encima, solo en los dedos, al llevar un arma. */
	HandGrip,
	/** Ninguna (valor por defecto de NextLoop). */
	None,
	MAX UMETA(Hidden)
};

/** Una acción sonando por encima de la locomoción. */
struct FDreamAnimSlot
{
	UAnimSequence* Anim = nullptr;
	UAnimSequence* NextLoop = nullptr; // al acabar Anim, pasa a esta en bucle (sentarse -> sentado)
	float Time = 0.f;
	float Rate = 1.f;
	float Weight = 0.f;
	float BlendIn = 0.1f;
	float BlendOut = 0.15f;
	bool bLoop = false;
	bool bHold = false;       // se queda en el último fotograma (muerte)
	bool bUpperBody = false;  // al moverse, las piernas siguen andando
	bool bStopping = false;

	bool IsActive() const { return Anim != nullptr; }
};

/** Foto del estado que se copia al proxy para evaluar la pose (puede ir en otro hilo). */
struct FDreamAnimSnapshot
{
	UAnimSequence* Idle = nullptr;
	UAnimSequence* Walk = nullptr;
	UAnimSequence* Run = nullptr;
	float IdleTime = 0.f;
	float LocoPhase = 0.f; // 0..1, compartida por andar y correr para que los pies casen
	float WalkWeight = 0.f;
	float RunWeight = 0.f;
	float MoveAlpha = 0.f; // 0 quieto, 1 andando: cuánto manda la locomoción en las piernas
	FDreamAnimSlot Previous;
	FDreamAnimSlot Current;
	UAnimSequence* HandGrip = nullptr;
	float HandGripWeight = 0.f;
};

/**
 * Proxy nativo: monta la pose sin Anim Blueprint. Mezcla reposo/andar/correr por velocidad y pone
 * encima las acciones (ataques, esquiva, golpes...), con la parte de abajo libre si el personaje se mueve.
 */
struct FDreamAnimInstanceProxy : public FAnimInstanceProxy
{
	FDreamAnimInstanceProxy() {}
	FDreamAnimInstanceProxy(UAnimInstance* InAnimInstance) : FAnimInstanceProxy(InAnimInstance) {}

	virtual bool Evaluate(FPoseContext& Output) override;

	FDreamAnimSnapshot Snapshot;

private:
	void BlendSlot(const FDreamAnimSlot& Slot, float MoveAlpha, FPoseContext& InOut);
	void BuildUpperBodyMask(const FCompactPose& Pose);
	void ApplyHandGrip(FPoseContext& InOut);

	TArray<bool> UpperBodyMask; // por índice de hueso compacto
	TArray<bool> RightFingerMask; // dedos de la mano derecha, por índice de hueso compacto
	bool bHasUpperBody = false;
};

/**
 * Animación de los personajes de Dreaming, toda en C++: no hace falta Anim Blueprint.
 * Busca sus animaciones por convención en /Game/Dreaming/Anims/<Personaje>/A_<Personaje>_<Accion>,
 * donde <Personaje> sale del nombre de la malla (SK_Kroker -> Kroker). Si falta alguna, se salta sin más.
 *
 * Los personajes la usan con PlayAction() (ver ADreamCharacterBase) y la locomoción va sola por velocidad.
 */
UCLASS(Transient, BlueprintType)
class DREAMING_API UDreamAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	/**
	 * Reproduce una acción por encima de la locomoción.
	 * @param Duration    segundos que debe durar (ajusta la velocidad); <= 0 usa la duración del asset.
	 * @param bLoop       se repite hasta StopAction o la siguiente acción.
	 * @param bHold       se queda en el último fotograma (muerte) hasta ResetToLocomotion.
	 * @param bUpperBody  si el personaje se mueve, las piernas siguen con la locomoción.
	 * @param NextLoop    al terminar, sigue con esta en bucle (p. ej. SitDown -> SitIdle).
	 * @return true si existía la animación.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Animation")
	bool PlayAction(EDreamAnim Action, float Duration = -1.f, bool bLoop = false, bool bHold = false,
		bool bUpperBody = false, float BlendIn = 0.1f, float BlendOut = 0.15f, EDreamAnim NextLoop = EDreamAnim::None);

	/** Suelta la acción actual con un fundido. */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Animation")
	void StopAction(float BlendOut = 0.2f);

	/** Quita cualquier acción de golpe (al reaparecer). */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Animation")
	void ResetToLocomotion();

	UFUNCTION(BlueprintPure, Category = "Dreaming|Animation")
	bool HasAnim(EDreamAnim Action) const;

	UFUNCTION(BlueprintPure, Category = "Dreaming|Animation")
	bool IsPlayingAction(EDreamAnim Action) const;

	/** Vuelve a buscar las animaciones (si se cambia la malla). */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Animation")
	void ReloadAnimations();

	/** Velocidad (cm/s) a la que la animación de andar no patina. Por encima, va más rápida. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Animation")
	float WalkAnimSpeed = 150.f;

	/** Velocidad (cm/s) a la que la animación de correr no patina. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Animation")
	float RunAnimSpeed = 330.f;

	/** Prefijo de las animaciones (Kroker, Maton...). Vacío = se deduce de la malla. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Animation")
	FString AnimPrefix;

	/** Cierra el puño derecho (A_<Personaje>_HandGrip). Si el dueño es un personaje, va solo: con arma, cerrado. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Animation")
	bool bHandGrip = false;

protected:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

private:
	void TickSlot(FDreamAnimSlot& Slot, float DeltaSeconds, bool bIsCurrent);
	UAnimSequence* GetAnim(EDreamAnim Action) const;

	/** Las animaciones cargadas, indexadas por EDreamAnim (UPROPERTY para que no las recoja el GC). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UAnimSequence>> Anims;

	FDreamAnimSlot Current;
	FDreamAnimSlot Previous;
	EDreamAnim CurrentAction = EDreamAnim::MAX;
	float IdleTime = 0.f;
	float LocoPhase = 0.f;
	float SmoothedSpeed = 0.f;
	float HandGripWeight = 0.f;
};
