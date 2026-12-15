#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class ADreamHUD;
class ADreamPlayerCharacter;
class UDreamBuildComponent;
class UDreamStickerData;
class UDreamWeaponData;
class SButton;
class SVerticalBox;

/**
 * Menú de equipo de la lucecita de enchufe ("Equipo"): donde se monta la build.
 *
 * - Armas que lleva encima: equipar, mejorar (+1, cobra realidad), pintar con la siguiente cera
 *   desbloqueada y guardar en el baúl. Las del baúl no pesan; se pueden volver a coger.
 * - Pegatinas: huecos del pijama y todas las que tiene. Pulsar una la pega en el primer hueco libre
 *   (o en el último si están llenos); pulsar un hueco la despega.
 * - Resumen: carga y voltereta, daño del arma por tipo, letras de escalado con la cera, defensas y efectos.
 *
 * Se navega con ratón, teclado o mando. B / Escape / Retroceso vuelven a las opciones de la lucecita.
 */
class SDreamBuildMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDreamBuildMenu) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ADreamHUD>, OwnerHUD)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	ADreamPlayerCharacter* GetPlayer() const;
	UDreamBuildComponent* GetBuild() const;

	/** Rehace las listas (al cambiar algo). Se hace en el siguiente Tick para no borrar el botón pulsado. */
	void RequestRebuild() { bRebuildPending = true; }
	void RebuildLists();

	TSharedRef<SButton> MakeButton(const FText& Label, TFunction<void()> OnPressed, int32 FontSize = 15);
	TSharedRef<SWidget> MakeWeaponRow(UDreamWeaponData* Weapon);
	TSharedRef<SWidget> MakeStoredWeaponRow(UDreamWeaponData* Weapon);
	TSharedRef<SWidget> MakeStickerRow(UDreamStickerData* Sticker);

	FText GetLoadText() const;
	FText GetWeaponSummaryText() const;
	FText GetDefenseSummaryText() const;
	FText GetEffectsSummaryText() const;

	/** Siguiente cera desbloqueada después de la actual (dando la vuelta a Normal). */
	uint8 GetNextInfusion(const UDreamWeaponData* Weapon) const;

	TWeakObjectPtr<ADreamHUD> OwnerHUD;
	TSharedPtr<SVerticalBox> WeaponList;
	TSharedPtr<SVerticalBox> StickerSlotList;
	TSharedPtr<SVerticalBox> StickerList;
	TSharedPtr<SButton> FirstButton;
	TSharedPtr<SButton> BackButton;
	FText LastMessage;
	bool bRebuildPending = false;
};
