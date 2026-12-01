#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Core/DreamTypes.h"

class ADreamHUD;
class ADreamPlayerCharacter;
class UDreamAttributeComponent;
class SButton;

/**
 * Subida de nivel con el gato misterioso, al estilo Dark Souls:
 * se reparten puntos en una asignación pendiente ([-] / [+]), se ve el coste total,
 * el nivel resultante y cómo cambian vida, aguante, lucidez y el daño del arma,
 * y solo al confirmar se cobra la realidad fragmentada.
 * Se navega con ratón, con teclado (flechas + Enter) o con mando (cruceta/stick + A).
 * B / Escape / Retroceso vuelven a las opciones de la lucecita sin gastar nada.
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
	TSharedRef<SWidget> MakePreviewRow(const FText& Label, TFunction<FText()> CurrentValue, TFunction<FText()> NewValue);

	ADreamPlayerCharacter* GetPlayer() const;
	UDreamAttributeComponent* GetAttributes() const;

	/** Copia los stats actuales a la asignación pendiente. */
	void ResetPending();

	int32 GetCurrentLevel() const;
	int32 GetPendingPoints() const;
	int32 GetPendingCost() const;
	int32 GetCostWithOneMore() const;
	int32 GetReality() const;

	bool CanIncrease(EDreamStat Stat) const;
	bool CanDecrease(EDreamStat Stat) const;
	void Increase(EDreamStat Stat);
	void Decrease(EDreamStat Stat);
	void Confirm();

	FText GetWeaponDamageText(bool bPending) const;

	TWeakObjectPtr<ADreamHUD> OwnerHUD;
	TSharedPtr<SButton> FirstButton;
	TSharedPtr<SButton> LeaveButton;
	FDreamStatBlock PendingStats;
};
