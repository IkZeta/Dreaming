#include "UI/SDreamHUDWidget.h"

#include "Characters/DreamPlayerCharacter.h"
#include "Combat/DreamBuildComponent.h"
#include "Combat/DreamAttributeComponent.h"
#include "Combat/DreamWeaponData.h"
#include "Styling/CoreStyle.h"
#include "UI/DreamHUD.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "World/DreamInteractable.h"

#define LOCTEXT_NAMESPACE "DreamHUD"

namespace DreamHUDStyle
{
	const FLinearColor HealthColor(0.75f, 0.12f, 0.15f);
	const FLinearColor StaminaColor(0.25f, 0.65f, 0.3f);
	const FLinearColor LucidityColor(0.35f, 0.45f, 0.95f);
	const FLinearColor TextColor(0.95f, 0.92f, 0.85f);
	const FLinearColor RealityColor(0.85f, 0.75f, 1.f);
}

void SDreamHUDWidget::Construct(const FArguments& InArgs)
{
	OwnerHUD = InArgs._OwnerHUD;

	auto Attr = [this]() -> UDreamAttributeComponent*
	{
		const ADreamHUD* HUD = OwnerHUD.Get();
		const ADreamPlayerCharacter* Player = HUD ? HUD->GetDreamPlayer() : nullptr;
		return Player ? Player->Attributes.Get() : nullptr;
	};

	const FSlateFontInfo SmallFont = FCoreStyle::GetDefaultFontStyle("Bold", 14);
	const FSlateFontInfo RealityFont = FCoreStyle::GetDefaultFontStyle("Bold", 22);
	const FSlateFontInfo PromptFont = FCoreStyle::GetDefaultFontStyle("Bold", 18);
	const FSlateFontInfo DeathFont = FCoreStyle::GetDefaultFontStyle("Bold", 64);

	ChildSlot
	[
		SNew(SOverlay)

		// Barras arriba a la izquierda
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding(40.f, 36.f)
		[
			SNew(SVerticalBox)
			.Visibility(this, &SDreamHUDWidget::GetGameplayVisibility)

			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				MakeBar([Attr]() { const UDreamAttributeComponent* A = Attr(); return A ? A->GetHealth() : 0.f; },
						[Attr]() { const UDreamAttributeComponent* A = Attr(); return A ? A->GetMaxHealth() : 1.f; },
						DreamHUDStyle::HealthColor, 0.35f)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				MakeBar([Attr]() { const UDreamAttributeComponent* A = Attr(); return A ? A->GetStamina() : 0.f; },
						[Attr]() { const UDreamAttributeComponent* A = Attr(); return A ? A->GetMaxStamina() : 1.f; },
						DreamHUDStyle::StaminaColor, 2.5f)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
			[
				MakeBar([Attr]() { const UDreamAttributeComponent* A = Attr(); return A ? A->GetLucidity() : 0.f; },
						[Attr]() { const UDreamAttributeComponent* A = Attr(); return A ? A->GetMaxLucidity() : 1.f; },
						DreamHUDStyle::LucidityColor, 3.f)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
			[
				SNew(STextBlock)
				.Font(SmallFont)
				.ColorAndOpacity(DreamHUDStyle::TextColor)
				.ShadowOffset(FVector2D(1.f, 1.f))
				.Text(this, &SDreamHUDWidget::GetWeaponText)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock)
				.Font(SmallFont)
				.ColorAndOpacity(DreamHUDStyle::TextColor)
				.ShadowOffset(FVector2D(1.f, 1.f))
				.Text(this, &SDreamHUDWidget::GetEyeDropsText)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock)
				.Font(SmallFont)
				.ColorAndOpacity(this, &SDreamHUDWidget::GetSpecialColor)
				.ShadowOffset(FVector2D(1.f, 1.f))
				.Text(this, &SDreamHUDWidget::GetSpecialText)
			]
		]

		// Realidad fragmentada abajo a la derecha
		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Bottom)
		.Padding(48.f, 40.f)
		[
			SNew(STextBlock)
			.Visibility(this, &SDreamHUDWidget::GetGameplayVisibility)
			.Font(RealityFont)
			.ColorAndOpacity(DreamHUDStyle::RealityColor)
			.ShadowOffset(FVector2D(2.f, 2.f))
			.Text(this, &SDreamHUDWidget::GetRealityText)
		]

		// Aviso de interacción abajo en el centro
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(0.f, 0.f, 0.f, 140.f)
		[
			SNew(SBorder)
			.Visibility(this, &SDreamHUDWidget::GetPromptVisibility)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.55f))
			.Padding(FMargin(18.f, 8.f))
			[
				SNew(STextBlock)
				.Font(PromptFont)
				.ColorAndOpacity(DreamHUDStyle::TextColor)
				.Text(this, &SDreamHUDWidget::GetPromptText)
			]
		]

		// El gato misterioso (tutorial) y el objetivo actual, arriba en el centro
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Top)
		.Padding(0.f, 70.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
					SNew(SBorder)
					.Visibility(this, &SDreamHUDWidget::GetCatVisibility)
					.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
					.BorderBackgroundColor(FLinearColor(0.05f, 0.03f, 0.1f, 0.8f))
					.Padding(FMargin(22.f, 12.f))
					[
						SNew(SBox)
						.MaxDesiredWidth(760.f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
							[
								SNew(STextBlock)
								.Font(SmallFont)
								.ColorAndOpacity(FLinearColor(0.75f, 0.6f, 1.f))
								.Text(LOCTEXT("CatName", "Mysterious cat"))
							]
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock)
								.Font(PromptFont)
								.AutoWrapText(true)
								.ColorAndOpacity(DreamHUDStyle::TextColor)
								.Text(this, &SDreamHUDWidget::GetCatText)
							]
						]
					]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 10.f, 0.f, 0.f)
			[
				SNew(SBorder)
				.Visibility(this, &SDreamHUDWidget::GetObjectiveVisibility)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.5f))
				.Padding(FMargin(16.f, 6.f))
				[
					SNew(STextBlock)
					.Font(SmallFont)
					.ColorAndOpacity(this, &SDreamHUDWidget::GetObjectiveColor)
					.Text(this, &SDreamHUDWidget::GetObjectiveText)
				]
			]
		]

		// Pantalla de muerte
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Visibility(this, &SDreamHUDWidget::GetDeathVisibility)
			.Font(DeathFont)
			.ColorAndOpacity(FLinearColor(0.9f, 0.85f, 1.f))
			.ShadowOffset(FVector2D(3.f, 3.f))
			.Text(LOCTEXT("WokeUp", "YOU WOKE UP"))
		]
	];
}

TSharedRef<SWidget> SDreamHUDWidget::MakeBar(TFunction<float()> GetCurrent, TFunction<float()> GetMax, const FLinearColor& Color, float PixelsPerPoint)
{
	// Como en el género, la barra se alarga al subir el stat.
	return SNew(SBox)
		.HeightOverride(14.f)
		.WidthOverride_Lambda([GetMax, PixelsPerPoint]() { return FOptionalSize(FMath::Clamp(GetMax() * PixelsPerPoint, 120.f, 900.f)); })
		[
			SNew(SProgressBar)
			.FillColorAndOpacity(Color)
			.Percent_Lambda([GetCurrent, GetMax]() -> TOptional<float>
			{
				const float Max = GetMax();
				return Max > 0.f ? GetCurrent() / Max : 0.f;
			})
		];
}

FText SDreamHUDWidget::GetRealityText() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	const ADreamPlayerCharacter* Player = HUD ? HUD->GetDreamPlayer() : nullptr;
	return FText::Format(LOCTEXT("RealityFmt", "{0}  Fragmented reality"), FText::AsNumber(Player ? Player->GetReality() : 0));
}

FText SDreamHUDWidget::GetEyeDropsText() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	const ADreamPlayerCharacter* Player = HUD ? HUD->GetDreamPlayer() : nullptr;
	if (!Player || !Player->HasEyeDrops())
	{
		return FText::GetEmpty();
	}
	return FText::Format(LOCTEXT("EyeDropsFmt", "[{0}] Eye drops: {1}/{2}"),
		HUD->GetKeyLabel(TEXT("Heal")), FText::AsNumber(Player->GetEyeDropCharges()), FText::AsNumber(Player->MaxEyeDropCharges));
}

FText SDreamHUDWidget::GetSpecialText() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	const ADreamPlayerCharacter* Player = HUD ? HUD->GetDreamPlayer() : nullptr;
	const UDreamWeaponData* Weapon = Player ? Player->GetEquippedWeapon() : nullptr;
	if (!Weapon)
	{
		return FText::GetEmpty();
	}

	// Una bolita por golpe necesario: llena = cargada.
	FString Pips;
	for (int32 Index = 0; Index < Player->GetSpecialChargeMax(); ++Index)
	{
		Pips += Index < Player->GetSpecialCharge() ? TEXT("\u25CF") : TEXT("\u25CB");
	}
	return FText::Format(LOCTEXT("SpecialFmt", "[{0}] {1} {2}"), HUD->GetKeyLabel(TEXT("Special")), Weapon->SpecialName, FText::FromString(Pips));
}

FSlateColor SDreamHUDWidget::GetSpecialColor() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	const ADreamPlayerCharacter* Player = HUD ? HUD->GetDreamPlayer() : nullptr;
	return (Player && Player->IsSpecialReady()) ? FSlateColor(FLinearColor(1.f, 0.82f, 0.4f)) : FSlateColor(DreamHUDStyle::TextColor);
}

FText SDreamHUDWidget::GetWeaponText() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	const ADreamPlayerCharacter* Player = HUD ? HUD->GetDreamPlayer() : nullptr;
	if (!Player)
	{
		return FText::GetEmpty();
	}
	const UDreamWeaponData* Weapon = Player->GetEquippedWeapon();
	FText WeaponName = Weapon ? Weapon->DisplayName : LOCTEXT("Unarmed", "Bare hands");
	// Nivel de mejora del arma (+3...), si tiene.
	if (Weapon && Player->Build)
	{
		const int32 Upgrade = Player->Build->GetWeaponState(Weapon).UpgradeLevel;
		if (Upgrade > 0)
		{
			WeaponName = FText::Format(LOCTEXT("WeaponUpgradeFmt", "{0} +{1}"), WeaponName, FText::AsNumber(Upgrade));
		}
	}
	const FText Kind = !Weapon ? FText::GetEmpty()
		: (Weapon->WeaponCategory == EDreamWeaponCategory::Magic ? LOCTEXT("MagicTag", "(Magic)") : LOCTEXT("EnergyTag", "(Energy)"));

	if (Player->WeaponSlots.Num() > 1)
	{
		return FText::Format(LOCTEXT("WeaponSwitchFmt", "{0} {1}   [{2}] Switch"), WeaponName, Kind, HUD->GetKeyLabel(TEXT("SwitchWeapon")));
	}
	return FText::Format(LOCTEXT("WeaponFmt", "{0} {1}"), WeaponName, Kind);
}

FText SDreamHUDWidget::GetPromptText() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	const ADreamPlayerCharacter* Player = HUD ? HUD->GetDreamPlayer() : nullptr;
	AActor* Target = Player ? Player->FindBestInteractable() : nullptr;
	if (!Target)
	{
		return FText::GetEmpty();
	}
	return FText::Format(LOCTEXT("PromptFmt", "[{0}]  {1}"), HUD->GetKeyLabel(TEXT("Interact")), IDreamInteractable::Execute_GetInteractionPrompt(Target));
}

EVisibility SDreamHUDWidget::GetPromptVisibility() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	const ADreamPlayerCharacter* Player = HUD ? HUD->GetDreamPlayer() : nullptr;
	const bool bShow = Player && !Player->IsDead() && !Player->IsAtNightLight() && Player->FindBestInteractable() != nullptr;
	return bShow ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
}

EVisibility SDreamHUDWidget::GetDeathVisibility() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	const ADreamPlayerCharacter* Player = HUD ? HUD->GetDreamPlayer() : nullptr;
	return (Player && Player->IsDead()) ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
}

EVisibility SDreamHUDWidget::GetCatVisibility() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	return (HUD && HUD->IsCatSpeaking()) ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
}

EVisibility SDreamHUDWidget::GetObjectiveVisibility() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	return (HUD && HUD->HasTutorialObjective()) ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
}

FText SDreamHUDWidget::GetObjectiveText() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	return HUD ? HUD->GetTutorialObjectiveText() : FText::GetEmpty();
}

FSlateColor SDreamHUDWidget::GetObjectiveColor() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	return (HUD && HUD->IsTutorialObjectiveDone()) ? FSlateColor(FLinearColor(0.55f, 1.f, 0.6f)) : FSlateColor(FLinearColor(1.f, 0.85f, 0.5f));
}

FText SDreamHUDWidget::GetCatText() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	return HUD ? HUD->GetCatLineText() : FText::GetEmpty();
}

EVisibility SDreamHUDWidget::GetGameplayVisibility() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	return (HUD && HUD->GetDreamPlayer()) ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
}

#undef LOCTEXT_NAMESPACE
