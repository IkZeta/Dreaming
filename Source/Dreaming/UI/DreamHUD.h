#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Core/DreamTypes.h"
#include "DreamHUD.generated.h"

class ADreamPlayerCharacter;
class FDreamInputDeviceTracker;
class SDreamHUDWidget;
class SDreamLevelUpMenu;

/**
 * HUD hecho por código (Slate + Canvas), sin assets:
 * - Barras de vida, estamina y lucidez, realidad fragmentada, leche caliente y arma.
 * - Aviso de interacción con la tecla del dispositivo en uso (teclado o mando).
 * - Barras de vida y postura sobre los enemigos y marca del objetivo fijado.
 * - Menú de la lucecita para subir nivel, navegable con ratón, teclado y mando.
 *
 * Más adelante se puede sustituir por UMG/CommonUI sin tocar la lógica del juego.
 */
UCLASS()
class DREAMING_API ADreamHUD : public AHUD
{
	GENERATED_BODY()

public:
	ADreamHUD();

	ADreamPlayerCharacter* GetDreamPlayer() const;

	bool IsUsingGamepad() const;

	/** Texto de la tecla de una acción según el dispositivo ("E" o "A"). */
	FText GetKeyLabel(FName ActionId) const;

	/** El gato misterioso dice una frase (ver ADreamTutorialTrigger para los marcadores de teclas). */
	void ShowCatLine(const FText& InLine, float Duration);

	/** Frase actual del gato con las teclas ya sustituidas, o vacío si no está hablando. */
	FText GetCatLineText() const;

	bool IsCatSpeaking() const { return CatLineTimeLeft > 0.f; }

	void RequestLevelUp(EDreamStat Stat);

	/** Confirma el reparto de puntos del menú del gato (cobra todos los niveles de golpe). */
	bool RequestConfirmLevelUp(const FDreamStatBlock& NewStats);
	void CloseLevelUpMenu();

	/** Muestra u oculta las barras sobre los enemigos. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	bool bShowEnemyBars = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	float EnemyBarRange = 2500.f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void DrawHUD() override;

private:
	void OpenLevelUpMenu();
	void DrawEnemyBars();
	void DrawLockOnMarker();

	TSharedPtr<SDreamHUDWidget> HUDWidget;
	TSharedPtr<SDreamLevelUpMenu> LevelUpMenu;
	TSharedPtr<FDreamInputDeviceTracker> InputTracker;
	bool bMenuOpen = false;

	FText CatLine;
	float CatLineTimeLeft = 0.f;
};
