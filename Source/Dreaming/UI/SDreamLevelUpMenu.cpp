#include "UI/SDreamLevelUpMenu.h"

#include "Characters/DreamPlayerCharacter.h"
#include "Combat/DreamAttributeComponent.h"
#include "Combat/DreamBuildComponent.h"
#include "Combat/DreamWeaponData.h"
#include "Styling/CoreStyle.h"
#include "UI/DreamHUD.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "DreamLevelUp"

namespace
{
	const FLinearColor MenuText(0.95f, 0.92f, 0.85f);
	const FLinearColor MenuDim(0.6f, 0.58f, 0.55f);
	const FLinearColor MenuWarm(1.f, 0.82f, 0.5f);
	const FLinearColor MenuUp(0.55f, 0.85f, 1.f);
	const FLinearColor MenuBad(0.9f, 0.4f, 0.4f);
	const FLinearColor CatPurple(0.75f, 0.6f, 1.f);

	FText RoundNumber(float Value)
	{
		return FText::AsNumber(FMath::RoundToInt(Value));
	}
}

void SDreamLevelUpMenu::Construct(const FArguments& InArgs)
{
	OwnerHUD = InArgs._OwnerHUD;
	ResetPending();

	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 28);
	const FSlateFontInfo BodyFont = FCoreStyle::GetDefaultFontStyle("Regular", 16);
	const FSlateFontInfo ItalicFont = FCoreStyle::GetDefaultFontStyle("Italic", 16);
	const FSlateFontInfo BoldFont = FCoreStyle::GetDefaultFontStyle("Bold", 16);

	TSharedRef<SVerticalBox> StatList = SNew(SVerticalBox);
	for (int32 Index = 0; Index < static_cast<int32>(EDreamStat::MAX); ++Index)
	{
		StatList->AddSlot().AutoHeight().Padding(0.f, 2.f)
		[
			MakeStatRow(static_cast<EDreamStat>(Index))
		];
	}

	TSharedRef<SVerticalBox> PreviewList = SNew(SVerticalBox);
	PreviewList->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
	[
		SNew(STextBlock).Font(BoldFont).ColorAndOpacity(MenuWarm)
		.Text(LOCTEXT("PreviewTitle", "What changes"))
	];
	PreviewList->AddSlot().AutoHeight()
	[
		MakePreviewRow(LOCTEXT("PrevLevel", "Level"),
			[this]() { return FText::AsNumber(GetCurrentLevel()); },
			[this]() { return FText::AsNumber(GetCurrentLevel() + GetPendingPoints()); })
	];
	PreviewList->AddSlot().AutoHeight()
	[
		MakePreviewRow(LOCTEXT("PrevHealth", "Health"),
			[this]() { const UDreamAttributeComponent* A = GetAttributes(); return A ? RoundNumber(A->ComputeMaxHealth(A->Stats)) : FText::GetEmpty(); },
			[this]() { const UDreamAttributeComponent* A = GetAttributes(); return A ? RoundNumber(A->ComputeMaxHealth(PendingStats)) : FText::GetEmpty(); })
	];
	PreviewList->AddSlot().AutoHeight()
	[
		MakePreviewRow(LOCTEXT("PrevStamina", "Stamina"),
			[this]() { const UDreamAttributeComponent* A = GetAttributes(); return A ? RoundNumber(A->ComputeMaxStamina(A->Stats)) : FText::GetEmpty(); },
			[this]() { const UDreamAttributeComponent* A = GetAttributes(); return A ? RoundNumber(A->ComputeMaxStamina(PendingStats)) : FText::GetEmpty(); })
	];
	PreviewList->AddSlot().AutoHeight()
	[
		MakePreviewRow(LOCTEXT("PrevLucidity", "Lucidity"),
			[this]() { const UDreamAttributeComponent* A = GetAttributes(); return A ? RoundNumber(A->ComputeMaxLucidity(A->Stats)) : FText::GetEmpty(); },
			[this]() { const UDreamAttributeComponent* A = GetAttributes(); return A ? RoundNumber(A->ComputeMaxLucidity(PendingStats)) : FText::GetEmpty(); })
	];
	// Efectos secundarios de los stats (ver UDreamBuildComponent::GetStatModifier).
	auto StatEffectRow = [this](const FText& Label, EDreamModifier Modifier)
	{
		auto Format = [Modifier](float Value)
		{
			return DreamBuild::IsPercentModifier(Modifier)
				? FText::Format(LOCTEXT("PctFmt", "+{0} %"), FText::AsNumber(FMath::RoundToInt(Value * 100.f)))
				: FText::Format(LOCTEXT("FlatFmt", "+{0}"), FText::AsNumber(FMath::RoundToFloat(Value * 10.f) / 10.f));
		};
		return MakePreviewRow(Label,
			[this, Modifier, Format]() { const UDreamAttributeComponent* A = GetAttributes(); return A ? Format(UDreamBuildComponent::GetStatModifier(Modifier, A->Stats)) : FText::GetEmpty(); },
			[this, Modifier, Format]() { return Format(UDreamBuildComponent::GetStatModifier(Modifier, PendingStats)); });
	};
	PreviewList->AddSlot().AutoHeight()
	[
		MakePreviewRow(LOCTEXT("PrevLoad", "Max equip load"),
			[this]() { const ADreamPlayerCharacter* P = GetPlayer(); return P && P->Build ? RoundNumber(P->Build->GetMaxEquipLoad()) : FText::GetEmpty(); },
			[this]() { const ADreamPlayerCharacter* P = GetPlayer(); return P && P->Build ? RoundNumber(P->Build->GetMaxEquipLoadWithStats(PendingStats)) : FText::GetEmpty(); })
	];
	PreviewList->AddSlot().AutoHeight()[ StatEffectRow(LOCTEXT("PrevKnock", "Knockback (Str)"), EDreamModifier::KnockbackPct) ];
	PreviewList->AddSlot().AutoHeight()[ StatEffectRow(LOCTEXT("PrevSpeed", "Attack speed (Dex)"), EDreamModifier::AttackSpeedPct) ];
	PreviewList->AddSlot().AutoHeight()[ StatEffectRow(LOCTEXT("PrevKnockRes", "Push resistance (End)"), EDreamModifier::KnockbackResistance) ];
	PreviewList->AddSlot().AutoHeight()[ StatEffectRow(LOCTEXT("PrevLucRegen", "Lucidity / s (Luc)"), EDreamModifier::LucidityRegen) ];
	PreviewList->AddSlot().AutoHeight()
	[
		MakePreviewRow(LOCTEXT("PrevDamage", "Weapon damage"),
			[this]() { return GetWeaponDamageText(false); },
			[this]() { return GetWeaponDamageText(true); })
	];

	ChildSlot
	.HAlign(HAlign_Center)
	.VAlign(VAlign_Center)
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(0.03f, 0.02f, 0.08f, 0.94f))
		.Padding(FMargin(36.f, 28.f))
		[
			SNew(SBox)
			.WidthOverride(880.f)
			[
				SNew(SVerticalBox)

				// --- Cabecera: el gato ---------------------------------------
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Font(TitleFont).ColorAndOpacity(CatPurple)
					.Text(LOCTEXT("Title", "Mysterious cat"))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 18.f)
				[
					SNew(STextBlock).Font(ItalicFont).AutoWrapText(true)
					.ColorAndOpacity_Lambda([this]()
					{
						const ADreamHUD* HUD = OwnerHUD.Get();
						return FSlateColor(HUD && HUD->IsCatSpeaking() ? CatPurple : MenuDim);
					})
					.Text_Lambda([this]()
					{
						// Si el gato tiene algo que decir (p. ej. al regalar las gotas), se ve aquí.
						const ADreamHUD* HUD = OwnerHUD.Get();
						if (HUD && HUD->IsCatSpeaking())
						{
							return FText::Format(LOCTEXT("CatQuoteFmt", "\"{0}\""), HUD->GetCatLineText());
						}
						return LOCTEXT("CatLine", "\"Shards of reality... Give them to me, and I will weave them into you. Choose carefully, little dreamer.\"");
					})
				]

				// --- Cuerpo: stats a la izquierda, previsualización a la derecha
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.1f).Padding(0.f, 0.f, 28.f, 0.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
						[
							SNew(STextBlock).Font(BoldFont).ColorAndOpacity(MenuWarm)
							.Text(LOCTEXT("StatsTitle", "Attributes"))
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							StatList
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							PreviewList
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 18.f, 0.f, 0.f)
						[
							SNew(STextBlock).Font(BodyFont).ColorAndOpacity(MenuText)
							.Text_Lambda([this]() { return FText::Format(LOCTEXT("RealityFmt", "Fragmented reality: {0}"), FText::AsNumber(GetReality())); })
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Font(BoldFont)
							.ColorAndOpacity_Lambda([this]() { return FSlateColor(GetPendingCost() > GetReality() ? MenuBad : MenuWarm); })
							.Text_Lambda([this]() { return FText::Format(LOCTEXT("CostFmt", "Cost: {0}"), FText::AsNumber(GetPendingCost())); })
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Font(BodyFont).ColorAndOpacity(MenuDim)
							.Text_Lambda([this]()
							{
								const int32 Next = GetCostWithOneMore() - GetPendingCost();
								return FText::Format(LOCTEXT("NextFmt", "Next point: {0}"), FText::AsNumber(Next));
							})
						]
					]
				]

				// --- Botones -------------------------------------------------
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 22.f, 0.f, 0.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 12.f, 0.f)
					[
						SNew(SButton)
						.ContentPadding(FMargin(16.f, 6.f))
						.IsEnabled_Lambda([this]() { return GetPendingPoints() > 0 && GetPendingCost() <= GetReality(); })
						.OnClicked_Lambda([this]() { Confirm(); return FReply::Handled(); })
						[
							SNew(STextBlock).Font(BoldFont).Text(LOCTEXT("Confirm", "Confirm"))
						]
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SAssignNew(LeaveButton, SButton)
						.ContentPadding(FMargin(16.f, 6.f))
						.OnClicked_Lambda([this]()
						{
							if (ADreamHUD* HUD = OwnerHUD.Get())
							{
								HUD->BackToNightLightOptions();
							}
							return FReply::Handled();
						})
						[
							SNew(STextBlock).Font(BoldFont)
							.Text_Lambda([this]()
							{
								const ADreamHUD* HUD = OwnerHUD.Get();
								return FText::Format(LOCTEXT("BackFmt", "[{0}] Back"), HUD ? HUD->GetKeyLabel(TEXT("Back")) : FText::GetEmpty());
							})
						]
					]
				]
			]
		]
	];
}

TSharedRef<SWidget> SDreamLevelUpMenu::MakeStatRow(EDreamStat Stat)
{
	const FSlateFontInfo BodyFont = FCoreStyle::GetDefaultFontStyle("Regular", 18);
	const FSlateFontInfo BoldFont = FCoreStyle::GetDefaultFontStyle("Bold", 18);

	TSharedPtr<SButton> PlusButton;

	TSharedRef<SWidget> Row =
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(BodyFont).ColorAndOpacity(MenuText)
			.Text(DreamStats::GetStatDisplayName(Stat))
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f)
		[
			SNew(SBox).WidthOverride(36.f).HAlign(HAlign_Right)
			[
				SNew(STextBlock).Font(BodyFont).ColorAndOpacity(MenuDim)
				.Text_Lambda([this, Stat]()
				{
					const UDreamAttributeComponent* A = GetAttributes();
					return FText::AsNumber(A ? A->GetStat(Stat) : 0);
				})
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(BodyFont).ColorAndOpacity(MenuDim).Text(FText::FromString(TEXT("→")))
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f, 12.f, 0.f)
		[
			SNew(SBox).WidthOverride(36.f).HAlign(HAlign_Right)
			[
				SNew(STextBlock).Font(BoldFont)
				.ColorAndOpacity_Lambda([this, Stat]() { return FSlateColor(CanDecrease(Stat) ? MenuUp : MenuText); })
				.Text_Lambda([this, Stat]() { return FText::AsNumber(PendingStats.Get(Stat)); })
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 4.f, 0.f)
		[
			SNew(SButton)
			.ContentPadding(FMargin(12.f, 0.f))
			.IsEnabled_Lambda([this, Stat]() { return CanDecrease(Stat); })
			.OnClicked_Lambda([this, Stat]() { Decrease(Stat); return FReply::Handled(); })
			[
				SNew(STextBlock).Font(BoldFont).Text(FText::FromString(TEXT("-")))
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SAssignNew(PlusButton, SButton)
			.ContentPadding(FMargin(12.f, 0.f))
			.IsEnabled_Lambda([this, Stat]() { return CanIncrease(Stat); })
			.OnClicked_Lambda([this, Stat]() { Increase(Stat); return FReply::Handled(); })
			[
				SNew(STextBlock).Font(BoldFont).Text(FText::FromString(TEXT("+")))
			]
		];

	if (!FirstButton.IsValid())
	{
		FirstButton = PlusButton;
	}
	return Row;
}

TSharedRef<SWidget> SDreamLevelUpMenu::MakePreviewRow(const FText& Label, TFunction<FText()> CurrentValue, TFunction<FText()> NewValue)
{
	const FSlateFontInfo BodyFont = FCoreStyle::GetDefaultFontStyle("Regular", 16);
	const FSlateFontInfo BoldFont = FCoreStyle::GetDefaultFontStyle("Bold", 16);

	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(BodyFont).ColorAndOpacity(MenuText).Text(Label)
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(64.f).HAlign(HAlign_Right)
			[
				SNew(STextBlock).Font(BodyFont).ColorAndOpacity(MenuDim)
				.Text_Lambda([CurrentValue]() { return CurrentValue(); })
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f)
		[
			SNew(STextBlock).Font(BodyFont).ColorAndOpacity(MenuDim).Text(FText::FromString(TEXT("→")))
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(64.f).HAlign(HAlign_Right)
			[
				SNew(STextBlock).Font(BoldFont)
				.ColorAndOpacity_Lambda([CurrentValue, NewValue]()
				{
					return FSlateColor(NewValue().EqualTo(CurrentValue()) ? MenuText : MenuUp);
				})
				.Text_Lambda([NewValue]() { return NewValue(); })
			]
		];
}

// --- Lógica de la asignación pendiente ------------------------------------------

ADreamPlayerCharacter* SDreamLevelUpMenu::GetPlayer() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	return HUD ? HUD->GetDreamPlayer() : nullptr;
}

UDreamAttributeComponent* SDreamLevelUpMenu::GetAttributes() const
{
	const ADreamPlayerCharacter* Player = GetPlayer();
	return Player ? Player->Attributes.Get() : nullptr;
}

void SDreamLevelUpMenu::ResetPending()
{
	if (const UDreamAttributeComponent* A = GetAttributes())
	{
		PendingStats = A->Stats;
	}
}

int32 SDreamLevelUpMenu::GetCurrentLevel() const
{
	const UDreamAttributeComponent* A = GetAttributes();
	return A ? A->Level : 0;
}

int32 SDreamLevelUpMenu::GetPendingPoints() const
{
	const UDreamAttributeComponent* A = GetAttributes();
	return A ? FMath::Max(0, A->CountAllocatedPoints(PendingStats)) : 0;
}

int32 SDreamLevelUpMenu::GetPendingCost() const
{
	return UDreamAttributeComponent::GetCostForLevels(GetCurrentLevel(), GetPendingPoints());
}

int32 SDreamLevelUpMenu::GetCostWithOneMore() const
{
	return UDreamAttributeComponent::GetCostForLevels(GetCurrentLevel(), GetPendingPoints() + 1);
}

int32 SDreamLevelUpMenu::GetReality() const
{
	const ADreamPlayerCharacter* Player = GetPlayer();
	return Player ? Player->GetReality() : 0;
}

bool SDreamLevelUpMenu::CanIncrease(EDreamStat Stat) const
{
	return GetAttributes() && PendingStats.Get(Stat) < 99 && GetCostWithOneMore() <= GetReality();
}

bool SDreamLevelUpMenu::CanDecrease(EDreamStat Stat) const
{
	const UDreamAttributeComponent* A = GetAttributes();
	return A && PendingStats.Get(Stat) > A->GetStat(Stat);
}

void SDreamLevelUpMenu::Increase(EDreamStat Stat)
{
	if (CanIncrease(Stat))
	{
		if (int32* Value = PendingStats.GetMutable(Stat))
		{
			++(*Value);
		}
	}
}

void SDreamLevelUpMenu::Decrease(EDreamStat Stat)
{
	if (CanDecrease(Stat))
	{
		if (int32* Value = PendingStats.GetMutable(Stat))
		{
			--(*Value);
		}
	}
}

void SDreamLevelUpMenu::Confirm()
{
	if (ADreamHUD* HUD = OwnerHUD.Get())
	{
		HUD->RequestConfirmLevelUp(PendingStats);
	}
	// Tanto si sale bien como si no, la asignación vuelve a partir de los stats reales.
	ResetPending();
}

FText SDreamLevelUpMenu::GetWeaponDamageText(bool bPending) const
{
	const ADreamPlayerCharacter* Player = GetPlayer();
	const UDreamAttributeComponent* A = GetAttributes();
	const UDreamWeaponData* Weapon = Player ? Player->GetEquippedWeapon() : nullptr;
	if (!Weapon || !A)
	{
		return FText::FromString(TEXT("-"));
	}
	// Con la mejora, la cera y las pegatinas del arma (lo que pega de verdad).
	const FDreamStatBlock& Stats = bPending ? PendingStats : A->Stats;
	const float Damage = Player->Build ? Player->Build->ComputeWeaponHit(Weapon, false, Stats).GetTotalDamage() : Weapon->CalculateDamage(Stats, false);
	return RoundNumber(Damage);
}

// --- Entrada ---------------------------------------------------------------------

FReply SDreamLevelUpMenu::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{
	// Al abrir, el foco va al primer "+" para navegar con mando o teclado.
	// Si no hay realidad para subir nada, va a "Volver".
	if (FirstButton.IsValid() && FirstButton->IsEnabled())
	{
		return FReply::Handled().SetUserFocus(FirstButton.ToSharedRef(), EFocusCause::SetDirectly);
	}
	if (LeaveButton.IsValid())
	{
		return FReply::Handled().SetUserFocus(LeaveButton.ToSharedRef(), EFocusCause::SetDirectly);
	}
	return FReply::Handled();
}

FReply SDreamLevelUpMenu::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::Escape || Key == EKeys::BackSpace || Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Gamepad_Special_Right)
	{
		if (ADreamHUD* HUD = OwnerHUD.Get())
		{
			HUD->BackToNightLightOptions();
		}
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

#undef LOCTEXT_NAMESPACE
