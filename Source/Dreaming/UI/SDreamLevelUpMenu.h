#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Core/DreamTypes.h"

class ADreamHUD;
class SButton;

/**
 * Menú de la lucecita: subir stats gastando realidad fragmentada.
 * Se navega con ratón, con teclado (flechas + Enter) o con mando (cruceta/stick + A).
 * B / Escape / Retroceso cierran el menú.
 */
class SDreamLevelUpMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDreamLevelUpMenu) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ADreamHUD>, OwnerHUD)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	TSharedRef<SWidget> MakeStatRow(EDreamStat Stat);

	int32 GetLevel() const;
	int32 GetReality() const;
	int32 GetCost() const;
	bool CanAffordLevel() const;

	TWeakObjectPtr<ADreamHUD> OwnerHUD;
	TSharedPtr<SButton> FirstButton;
};
