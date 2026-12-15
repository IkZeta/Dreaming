#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class ADreamHUD;
class SButton;
class SVerticalBox;
class SWidgetSwitcher;

/**
 * Menú que sale al sentarse junto a una lucecita de enchufe:
 * Descansar, Subir de nivel (aparece el gato), Viajar (a otra lucecita encendida) y Levantarse.
 * Se navega con ratón, teclado o mando. B / Escape / Retroceso = levantarse.
 */
class SDreamNightLightMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDreamNightLightMenu) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ADreamHUD>, OwnerHUD)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	TSharedRef<SButton> MakeOption(const FText& Label, TFunction<void()> OnPressed);

	/** Página de viaje: una opción por cada lucecita encendida (menos en la que está). */
	void OpenTravelPage();
	void CloseTravelPage();
	bool CanTravel() const;

	TWeakObjectPtr<ADreamHUD> OwnerHUD;
	TSharedPtr<SButton> FirstButton;
	TSharedPtr<SButton> TravelButton;
	TSharedPtr<SWidgetSwitcher> PageSwitcher;
	TSharedPtr<SVerticalBox> TravelList;
	TSharedPtr<SButton> FirstTravelButton;

	/** Momento (segundos de plataforma) del último descanso, para mostrar el aviso un rato. */
	double LastRestTime = -100.0;
};
