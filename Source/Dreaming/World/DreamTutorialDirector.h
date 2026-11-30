#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DreamTutorialDirector.generated.h"

class ADreamPlayerCharacter;
class ADreamHUD;
class USceneComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;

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
};

/**
 * El gato misterioso como tutorial, paso a paso (como en Dreamed): aparece junto a Kroker,
 * le habla mirándole, deja el objetivo en pantalla y no pasa al siguiente hasta que lo ha hecho.
 * Si Kroker se aleja, el gato vuelve a aparecer a su lado.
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
	void ShowCat(bool bShow);
	void PlaceCatNear(const ADreamPlayerCharacter* Player);
	void UpdateCatAnimation(bool bTalking);

	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> CatModel;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> CatPlaceholder;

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
