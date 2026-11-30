#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class ADreamHUD;

/** Capa principal del HUD: barras, realidad fragmentada, avisos y pantalla de muerte. */
class SDreamHUDWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDreamHUDWidget) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ADreamHUD>, OwnerHUD)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeBar(TFunction<float()> GetCurrent, TFunction<float()> GetMax, const FLinearColor& Color, float PixelsPerPoint);

	FText GetRealityText() const;
	FText GetEyeDropsText() const;
	FText GetSpecialText() const;
	FSlateColor GetSpecialColor() const;
	FText GetWeaponText() const;
	FText GetPromptText() const;
	EVisibility GetPromptVisibility() const;
	EVisibility GetDeathVisibility() const;
	EVisibility GetCatVisibility() const;
	FText GetCatText() const;
	EVisibility GetObjectiveVisibility() const;
	FText GetObjectiveText() const;
	FSlateColor GetObjectiveColor() const;
	EVisibility GetGameplayVisibility() const;

	TWeakObjectPtr<ADreamHUD> OwnerHUD;
};
