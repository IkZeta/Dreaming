#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/DreamInteractable.h"
#include "DreamNightLight.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class USceneComponent;

/**
 * Lucecita de enchufe: la "hoguera" de Dreaming.
 * Son las lucecitas que se dejan enchufadas para que los niños no tengan miedo al dormir.
 *
 * Al interactuar: se enciende (si no lo estaba), se descansa, se recupera todo,
 * pasa a ser el punto de reaparición y se puede subir de nivel.
 */
UCLASS(Blueprintable)
class DREAMING_API ADreamNightLight : public AActor, public IDreamInteractable
{
	GENERATED_BODY()

public:
	ADreamNightLight();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NightLight")
	TObjectPtr<USphereComponent> InteractionArea;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NightLight")
	TObjectPtr<UStaticMeshComponent> PlugMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NightLight")
	TObjectPtr<UPointLightComponent> Glow;

	/** El gato misterioso aparece junto a la lucecita al descansar: es quien sube de nivel a Kroker. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NightLight")
	TObjectPtr<USceneComponent> CatSpot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NightLight")
	TObjectPtr<UStaticMeshComponent> CatBody;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NightLight")
	TObjectPtr<UStaticMeshComponent> CatHead;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NightLight")
	TObjectPtr<UStaticMeshComponent> CatEarLeft;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NightLight")
	TObjectPtr<UStaticMeshComponent> CatEarRight;

	UFUNCTION(BlueprintCallable, Category = "NightLight")
	void SetCatPresent(bool bPresent);

	UFUNCTION(BlueprintImplementableEvent, Category = "NightLight")
	void OnCatPresenceChanged(bool bPresent);

	/** Dónde aparece el jugador al reaparecer en esta lucecita. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NightLight")
	TObjectPtr<USceneComponent> RespawnPoint;

	/** Nombre visible en el menú de viaje (localizable). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NightLight")
	FText LightName;

	/**
	 * Identificador para la partida guardada. Ponle uno fijo (p. ej. "Casa_Pasillo") a las lucecitas de los mapas:
	 * si se deja vacío se usa su posición, así que moverla haría que una partida vieja no la reconozca.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NightLight")
	FName LightId;

	UFUNCTION(BlueprintPure, Category = "NightLight")
	FName GetLightId() const;

	/** Nombre para los menús: LightName o, si no tiene, "Lucecita". */
	UFUNCTION(BlueprintPure, Category = "NightLight")
	FText GetDisplayName() const;

	/** Lucecitas encendidas del mundo, ordenadas por nombre (para el menú de viaje). */
	UFUNCTION(BlueprintCallable, Category = "NightLight", meta = (WorldContext = "WorldContextObject"))
	static TArray<ADreamNightLight*> GetLitNightLights(const UObject* WorldContextObject);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category = "NightLight")
	bool bLit = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NightLight")
	float LitIntensity = 2500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NightLight")
	float UnlitIntensity = 80.f;

	UFUNCTION(BlueprintCallable, Category = "NightLight")
	void Light();

	UFUNCTION(BlueprintPure, Category = "NightLight")
	FTransform GetRespawnTransform() const;

	virtual void Interact_Implementation(ADreamPlayerCharacter* Player) override;
	virtual FText GetInteractionPrompt_Implementation() const override;

	/** Para efectos al encenderse por primera vez ("Lucecita encendida"). */
	UFUNCTION(BlueprintImplementableEvent, Category = "NightLight")
	void OnLit();

protected:
	virtual void BeginPlay() override;

private:
	void UpdateGlow();

	/** true si se usa el modelo importado en vez de la bolita provisional. */
	bool bUsingModel = false;
};
