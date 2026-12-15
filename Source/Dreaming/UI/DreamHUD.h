#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Core/DreamTypes.h"
#include "DreamHUD.generated.h"

class ADreamPlayerCharacter;
class FDreamInputDeviceTracker;
class SDreamHUDWidget;
class SDreamLevelUpMenu;
class SDreamNightLightMenu;
class SWidget;

/** Página del menú de la lucecita que se ve ahora. */
enum class EDreamLightMenuPage : uint8
{
	None,
	Options,
	LevelUp,
	/** Equipo: mejorar armas, ceras, pegatinas y baúl (SDreamBuildMenu). */
	Equipment
};

/** Estado visual de la barra de cada enemigo: tramo amarillo que se vacía con retraso y daño acumulado. */
struct FDreamEnemyBarState
{
	float TrailPct = 1.f;
	float LastHealth = -1.f;
	float DamageShown = 0.f;
	double LastHitTime = -100.0;
};

/**
 * HUD hecho por código (Slate + Canvas), sin assets:
 * - Barras de vida, estamina y lucidez, realidad fragmentada, gotas para los ojos y arma.
 * - Aviso de interacción con la tecla del dispositivo en uso (teclado o mando).
 * - Barras de vida y postura sobre los enemigos y marca del objetivo fijado.
 * - Menú de la lucecita (descansar, subir de nivel con el gato, levantarse), navegable con ratón, teclado y mando.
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

	/** Sustituye {Move}, {Attack}... por la tecla del dispositivo en uso. */
	FText FormatWithKeys(const FText& InText) const;

	/** Objetivo del tutorial que se queda en pantalla hasta que se cumple (p. ej. "Coge el bate [F]"). */
	void SetTutorialObjective(const FText& InObjective);
	void CompleteTutorialObjective();
	void ClearTutorialObjective();
	FText GetTutorialObjectiveText() const;
	bool HasTutorialObjective() const { return !TutorialObjective.IsEmpty(); }
	bool IsTutorialObjectiveDone() const { return bTutorialObjectiveDone; }

	void RequestLevelUp(EDreamStat Stat);

	/** Confirma el reparto de puntos del menú del gato (cobra todos los niveles de golpe). */
	bool RequestConfirmLevelUp(const FDreamStatBlock& NewStats);

	/** Opción "Subir de nivel": aparece el gato y se abre su menú. */
	void OpenLevelUpPage();

	/** Opción "Equipo": mejorar y pintar armas, pegatinas y baúl. */
	void OpenEquipmentPage();

	/** Desde el menú del gato vuelve a las opciones de la lucecita (el gato se va). */
	void BackToNightLightOptions();

	/** Se levanta de la lucecita y cierra el menú. */
	void CloseNightLightMenu();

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
	void ShowLightPage(EDreamLightMenuPage Page);
	void RemoveLightWidget();
	void SetCatAtLight(bool bPresent) const;
	void DrawEnemyBars();
	void DrawLockOnMarker();

	TSharedPtr<SDreamHUDWidget> HUDWidget;
	TSharedPtr<SWidget> LightMenuWidget;
	EDreamLightMenuPage LightPage = EDreamLightMenuPage::None;
	TSharedPtr<FDreamInputDeviceTracker> InputTracker;

	TMap<TWeakObjectPtr<const AActor>, FDreamEnemyBarState> EnemyBars;

	FText CatLine;
	FText TutorialObjective;
	bool bTutorialObjectiveDone = false;
	float CatLineTimeLeft = 0.f;
};
