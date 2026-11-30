#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DreamTutorialDirector.generated.h"

class ADreamPlayerCharacter;
class ADreamHUD;
class USceneComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UCameraComponent;
class UPointLightComponent;

/** Fases de la aparición del gato en cada paso del tutorial. */
enum class EDreamCatScene : uint8
{
	None,
	TravelIn,	// la cámara viaja a la nube mientras se forma
	Talking,	// el gato sale de la nube y habla
	Leaving,	// el gato vuelve a la nube, se deshace y la cámara vuelve a Kroker
};

/** Lo que tiene que hacer el jugador para pasar un paso del tutorial. */
UENUM(BlueprintType)
enum class EDreamTutorialGoal : uint8
{
	/** Solo escuchar al gato (pasa al terminar la frase). */
	Listen,
	Move,
	Look,
	PickWeapon,
	PickPajama,
	LightAttack,
	HeavyAttack,
	Dodge,
	Block,
	LockOn,
	Special,
	DefeatEnemies,
	UseLadder,
	/** Llegar a GoalX (avanzando por el pasillo). */
	ReachX
};

/** Un paso del tutorial: el gato dice algo y espera a que lo hagas. */
USTRUCT(BlueprintType)
struct FDreamTutorialStep
{
	GENERATED_BODY()

	/** Lo que dice el gato (admite {Move}, {Attack}... con la tecla del dispositivo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (MultiLine = true))
	FText Line;

	/** Objetivo que se queda en pantalla hasta cumplirlo (vacío = sin objetivo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Objective;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EDreamTutorialGoal Goal = EDreamTutorialGoal::Listen;

	/** Cuántas veces (golpes, enemigos...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Count = 1;

	/** El paso no empieza hasta que el jugador pasa de esta X (el desván es un pasillo hacia +X). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float StartX = -1.e9f;

	/** Si el jugador ya ha pasado de aquí, el paso se da por hecho (no bloquea a quien ya sabe jugar). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float SkipX = 1.e9f;

	/** Para ReachX. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float GoalX = 0.f;

	/**
	 * Explicación importante: Kroker se para y el gato sale de su nube (solo si no hay pelea en marcha).
	 * Si es false (controles y avisos sencillos), solo sale una tarjetita arriba y el juego sigue.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bCinematic = false;
};

/**
 * El gato misterioso como tutorial, paso a paso (como en Dreamed). En cada paso Kroker se detiene,
 * la cámara viaja hasta una nube que se forma en el aire, de ella sale el gato y explica lo que toca.
 * Al terminar, el gato vuelve a la nube, la cámara regresa y el jugador recupera el control con el
 * objetivo en pantalla. El siguiente paso no llega hasta cumplirlo.
 */
UCLASS(Blueprintable)
class DREAMING_API ADreamTutorialDirector : public AActor
{
	GENERATED_BODY()

public:
	ADreamTutorialDirector();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	TArray<FDreamTutorialStep> Steps;

	/** Pausa entre un paso cumplido y el siguiente. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	float PauseBetweenSteps = 1.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tutorial")
	TObjectPtr<USceneComponent> CatSpot;

	/** Se escala para que el gato "salga" de la nube. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tutorial")
	TObjectPtr<USceneComponent> CatPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tutorial")
	TObjectPtr<USceneComponent> CloudRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tutorial")
	TObjectPtr<UCameraComponent> SceneCamera;

	/** Luz de relleno junto a la cámara para que la cara del gato no quede a contraluz. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tutorial")
	TObjectPtr<UPointLightComponent> CatFillLight;

	/** Altura de la nube sobre los pies de Kroker. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial|Scene")
	float CloudHeight = 140.f;

	/** Distancia de la nube delante de Kroker. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial|Scene")
	float CloudDistance = 260.f;

	/** Segundos del travelling de ida (y lo que tarda en formarse la nube). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial|Scene")
	float TravelTime = 1.f;

	/** Segundos que tarda la cámara en volver a Kroker. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial|Scene")
	float ReturnTime = 0.7f;

	UFUNCTION(BlueprintPure, Category = "Tutorial")
	bool IsFinished() const { return CurrentStep >= Steps.Num(); }

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	ADreamPlayerCharacter* GetPlayer() const;
	ADreamHUD* GetHUD() const;

	void StartStep(int32 Index);
	void CompleteStep();
	bool IsGoalMet(const FDreamTutorialStep& Step, const ADreamPlayerCharacter* Player) const;
	int32 GetCounter(EDreamTutorialGoal Goal, const ADreamPlayerCharacter* Player) const;

	void BuildCat();
	void BuildCloud();
	void ShowCat(bool bShow);
	void UpdateCatAnimation(bool bTalking);

	/** Coloca la nube delante de donde mira Kroker (sin meterla en paredes ni techo) y la cámara. */
	void PlaceScene(const ADreamPlayerCharacter* Player);
	void BeginCatScene(ADreamPlayerCharacter* Player);
	void TickCatScene(ADreamPlayerCharacter* Player, const FDreamTutorialStep& Step, float DeltaSeconds);
	void EndCatScene(ADreamPlayerCharacter* Player);
	void SetSceneLock(ADreamPlayerCharacter* Player, bool bLock);
	/** Hay algún enemigo peleando con Kroker (entonces el gato nunca interrumpe). */
	bool IsAnyEnemyInCombat() const;
	/** Tarjeta arriba con la frase del gato, sin parar el juego. */
	void ShowCard(const FDreamTutorialStep& Step);

	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> CatModel;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> CatPlaceholder;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> CloudParts;

	/** Recorrido de la cámara en curva (por un lado de Kroker, sin atravesarle la cabeza). */
	void UpdateTravelCamera(float Alpha, bool bReturning);
	FVector TravelFrom = FVector::ZeroVector;
	FRotator TravelFromRot = FRotator::ZeroRotator;
	FVector TravelControl = FVector::ZeroVector;
	FVector SceneCamLoc = FVector::ZeroVector;
	FRotator SceneCamRot = FRotator::ZeroRotator;

	EDreamCatScene Scene = EDreamCatScene::None;
	float SceneTime = 0.f;
	bool bLineShown = false;
	bool bCatHasAppearAnim = false;
	bool bCatHasVanishAnim = false;
	bool bWasInvulnerable = false;

	int32 CurrentStep = -1;
	bool bStepActive = false;
	bool bStepDone = false;
	float StateTime = 0.f;
	float LineTime = 0.f;
	bool bCatTalking = false;

	// Referencias al empezar el paso, para medir lo que ha hecho desde entonces.
	int32 CounterAtStart = 0;
	FVector LocationAtStart = FVector::ZeroVector;
	float LastYaw = 0.f;
	float LookAccumulated = 0.f;
	float MovedAccumulated = 0.f;
	FVector LastLocation = FVector::ZeroVector;
};
