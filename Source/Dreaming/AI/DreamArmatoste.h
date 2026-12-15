#pragma once

#include "CoreMinimal.h"
#include "AI/DreamPatternEnemy.h"
#include "DreamArmatoste.generated.h"

class UStaticMesh;
class UStaticMeshComponent;

/**
 * El Armatoste: una estantería viva con dos brazos grises. Sus ojos están escondidos detrás de los libros
 * y se van viendo a medida que los tira. Es acorazado: no se le hace daño, hay que romperle la postura
 * y echarlo a un agujero.
 *
 * - Lanza libros (uno, o tres en abanico) desde lejos. Cada libro lanzado sale de la estantería.
 * - Cuantos más libros ha tirado, más se le ven los ojos: más postura le quitan los golpes y menos aguanta los empujes.
 *   Hacer que tire libros es la forma de prepararlo para el agujero.
 * - De cerca: manotazo rápido, barrido con los dos brazos (mucho empuje, lo prefiere con un agujero detrás de Kroker)
 *   y Desplome: se deja caer hacia delante; tras él se queda expuesto.
 *
 * Modelo: si la malla tiene huesos "book_XX", se ocultan al lanzar cada libro (en orden de nombre) y el número de libros
 * sale de ellos. El parámetro escalar EyeRevealParameter (0..1) se pone en sus materiales para iluminar los ojos.
 * Sin modelo, se crean libros y ojos provisionales delante del cilindro.
 */
UCLASS(Blueprintable)
class DREAMING_API ADreamArmatoste : public ADreamPatternEnemy
{
	GENERATED_BODY()

public:
	ADreamArmatoste();

	/** Libros en la estantería (si el modelo tiene huesos book_XX, manda el modelo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Armatoste", meta = (ClampMin = 0))
	int32 TotalBooks = 12;

	/** Prefijo de los huesos de los libros en el modelo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Armatoste")
	FString BookBonePrefix = TEXT("book_");

	/** Parámetro escalar de sus materiales con lo que se le ven los ojos (0 = escondidos, 1 = del todo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Armatoste")
	FName EyeRevealParameter = TEXT("EyeReveal");

	/** Huesos de las manos de donde salen los libros (se alternan). Si no existen, salen de la estantería. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Armatoste")
	FName LeftHandBone = TEXT("hand_l");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Armatoste")
	FName RightHandBone = TEXT("hand_r");

	/** Malla del libro lanzado. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Armatoste")
	TSoftObjectPtr<UStaticMesh> BookMesh;

	/** Postura extra que le quitan los golpes con todos los ojos al aire (1,5 = +150 %). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Armatoste", meta = (ClampMin = 0))
	float MaxEyePoiseBonus = 1.5f;

	/** Resistencia al empuje que le queda con todos los ojos al aire (0,5 = la mitad). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Armatoste", meta = (ClampMin = 0, ClampMax = 1))
	float ExposedKnockbackResistanceScale = 0.5f;

	UFUNCTION(BlueprintPure, Category = "Dreaming|Armatoste")
	int32 GetBooksLeft() const { return BooksLeft; }

	/** 0 = estantería llena (ojos escondidos), 1 = sin libros (ojos al aire). */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Armatoste")
	float GetEyeExposure() const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnBooksChanged(int32 NewBooksLeft, int32 MaxBooks);

	virtual void ReceiveDreamHit(float Damage, float PoiseDamage, FVector Direction, float KnockbackForce, AActor* HitInstigator) override;
	virtual void ResetEnemy() override;

protected:
	virtual void BeginPlay() override;
	virtual bool CanUseMove(const FDreamEnemyMove& Move) const override;
	virtual void FireMoveProjectiles(const FDreamEnemyMove& Move, ADreamPlayerCharacter* Player) override;

private:
	void RemoveBooks(int32 Count);
	void RefreshBookVisuals();
	void BuildPlaceholderShelf();
	FVector GetThrowStart();

	int32 BooksLeft = 0;
	float BaseKnockbackResistance = 0.f;
	int32 NextHand = 0;

	/** Huesos de los libros del modelo, en el orden en que se lanzan. */
	TArray<FName> BookBones;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> PlaceholderBooks;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> LoadedBookMesh;
};
