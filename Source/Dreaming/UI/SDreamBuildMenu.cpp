#include "UI/SDreamBuildMenu.h"

#include "Characters/DreamPlayerCharacter.h"
#include "Combat/DreamAttributeComponent.h"
#include "Combat/DreamBuildComponent.h"
#include "Combat/DreamPajamaData.h"
#include "Combat/DreamStickerData.h"
#include "Combat/DreamWeaponData.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "UI/DreamHUD.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "DreamBuildMenu"

namespace
{
	const FLinearColor BuildMenuText(0.95f, 0.92f, 0.85f);
	const FLinearColor BuildMenuDim(0.6f, 0.58f, 0.55f);
	const FLinearColor BuildMenuWarm(1.f, 0.82f, 0.5f);
	const FLinearColor BuildMenuGood(0.55f, 0.85f, 1.f);
	const FLinearColor BuildMenuBad(0.9f, 0.4f, 0.4f);

	FText Pct(float Value)
	{
		return FText::Format(LOCTEXT("PctFmt", "{0} %"), FText::AsNumber(FMath::RoundToInt(Value * 100.f)));
	}

	FText Num(float Value)
	{
		FNumberFormattingOptions Options;
		Options.MaximumFractionalDigits = 1;
		return FText::AsNumber(Value, &Options);
	}

	FText WeaponLabel(const UDreamWeaponData* Weapon, const UDreamBuildComponent* Build)
	{
		if (!Weapon)
		{
			return LOCTEXT("Unarmed", "Bare hands");
		}
		const FDreamWeaponState State = Build ? Build->GetWeaponState(Weapon) : FDreamWeaponState();
		const FText Upgrade = FText::Format(LOCTEXT("UpgradeFmt", "+{0}"), FText::AsNumber(State.UpgradeLevel));
		if (State.Infusion == EDreamInfusion::Standard)
		{
			return FText::Format(LOCTEXT("WeaponLabelFmt", "{0} {1}"), Weapon->DisplayName, Upgrade);
		}
		return FText::Format(LOCTEXT("WeaponLabelInfFmt", "{0} {1} ({2})"), Weapon->DisplayName, Upgrade,
			DreamBuild::GetInfusionDisplayName(State.Infusion));
	}

	FText JoinLines(const TArray<FText>& Lines)
	{
		return FText::Join(FText::FromString(TEXT("\n")), Lines);
	}
}

void SDreamBuildMenu::Construct(const FArguments& InArgs)
{
	OwnerHUD = InArgs._OwnerHUD;

	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 28);
	const FSlateFontInfo HeaderFont = FCoreStyle::GetDefaultFontStyle("Bold", 17);
	const FSlateFontInfo BodyFont = FCoreStyle::GetDefaultFontStyle("Regular", 14);

	BackButton = MakeButton(LOCTEXT("Back", "Back"), [this]()
	{
		if (ADreamHUD* HUD = OwnerHUD.Get())
		{
			HUD->BackToNightLightOptions();
		}
	}, 17);

	auto Header = [HeaderFont](const FText& Text)
	{
		return SNew(STextBlock).Font(HeaderFont).ColorAndOpacity(BuildMenuWarm).Text(Text);
	};

	ChildSlot
	.HAlign(HAlign_Center)
	.VAlign(VAlign_Center)
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(0.04f, 0.03f, 0.06f, 0.94f))
		.Padding(FMargin(30.f, 24.f))
		[
			SNew(SBox)
			.WidthOverride(1240.f)
			.HeightOverride(720.f)
			[
				SNew(SVerticalBox)

				// --- Cabecera ----------------------------------------------------------
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)
					[
						SNew(STextBlock).Font(TitleFont).ColorAndOpacity(BuildMenuWarm)
						.Text(LOCTEXT("Title", "Equipment"))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock).Font(HeaderFont).ColorAndOpacity(BuildMenuText)
						.Text_Lambda([this]() { return GetLoadText(); })
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 12.f)
				[
					SNew(STextBlock).Font(BodyFont).AutoWrapText(true)
					.ColorAndOpacity_Lambda([this]() { return FSlateColor(LastMessage.IsEmpty() ? BuildMenuDim : BuildMenuGood); })
					.Text_Lambda([this]()
					{
						if (!LastMessage.IsEmpty())
						{
							return LastMessage;
						}
						const ADreamPlayerCharacter* Player = GetPlayer();
						return FText::Format(LOCTEXT("RealityFmt", "Fragmented reality: {0}"), FText::AsNumber(Player ? Player->GetReality() : 0));
					})
				]

				// --- Tres columnas ------------------------------------------------------
				+ SVerticalBox::Slot().FillHeight(1.f)
				[
					SNew(SHorizontalBox)

					// Armas
					+ SHorizontalBox::Slot().FillWidth(1.15f).Padding(0.f, 0.f, 18.f, 0.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
						[
							Header(LOCTEXT("WeaponsTitle", "Weapons"))
						]
						+ SVerticalBox::Slot().FillHeight(1.f)
						[
							SNew(SScrollBox)
							+ SScrollBox::Slot()
							[
								SAssignNew(WeaponList, SVerticalBox)
							]
						]
					]

					// Pegatinas
					+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 18.f, 0.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
						[
							Header(LOCTEXT("StickersTitle", "Stickers on the pajamas"))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
						[
							SAssignNew(StickerSlotList, SVerticalBox)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
						[
							Header(LOCTEXT("StickerBookTitle", "Sticker album"))
						]
						+ SVerticalBox::Slot().FillHeight(1.f)
						[
							SNew(SScrollBox)
							+ SScrollBox::Slot()
							[
								SAssignNew(StickerList, SVerticalBox)
							]
						]
					]

					// Resumen
					+ SHorizontalBox::Slot().FillWidth(0.95f)
					[
						SNew(SScrollBox)
						+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 6.f)
						[
							Header(LOCTEXT("InHandTitle", "In hand"))
						]
						+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 14.f)
						[
							SNew(STextBlock).Font(BodyFont).ColorAndOpacity(BuildMenuText).AutoWrapText(true)
							.Text_Lambda([this]() { return GetWeaponSummaryText(); })
						]
						+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 6.f)
						[
							Header(LOCTEXT("DefenseTitle", "Defense"))
						]
						+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 14.f)
						[
							SNew(STextBlock).Font(BodyFont).ColorAndOpacity(BuildMenuText).AutoWrapText(true)
							.Text_Lambda([this]() { return GetDefenseSummaryText(); })
						]
						+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 6.f)
						[
							Header(LOCTEXT("EffectsTitle", "Effects"))
						]
						+ SScrollBox::Slot()
						[
							SNew(STextBlock).Font(BodyFont).ColorAndOpacity(BuildMenuText).AutoWrapText(true)
							.Text_Lambda([this]() { return GetEffectsSummaryText(); })
						]
					]
				]

				// --- Pie ------------------------------------------------------------------
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()
					[
						BackButton.ToSharedRef()
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Right).VAlign(VAlign_Center)
					[
						SNew(STextBlock).Font(BodyFont).ColorAndOpacity(BuildMenuDim)
						.Text_Lambda([this]()
						{
							const ADreamHUD* HUD = OwnerHUD.Get();
							return FText::Format(LOCTEXT("BackHint", "[{0}] Back"), HUD ? HUD->GetKeyLabel(TEXT("Back")) : FText::GetEmpty());
						})
					]
				]
			]
		]
	];

	RebuildLists();
}

ADreamPlayerCharacter* SDreamBuildMenu::GetPlayer() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	return HUD ? HUD->GetDreamPlayer() : nullptr;
}

UDreamBuildComponent* SDreamBuildMenu::GetBuild() const
{
	const ADreamPlayerCharacter* Player = GetPlayer();
	return Player ? Player->Build.Get() : nullptr;
}

TSharedRef<SButton> SDreamBuildMenu::MakeButton(const FText& Label, TFunction<void()> OnPressed, int32 FontSize)
{
	return SNew(SButton)
		.ContentPadding(FMargin(10.f, 4.f))
		.OnClicked_Lambda([OnPressed]()
		{
			OnPressed();
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", FontSize))
			.Text(Label)
		];
}

void SDreamBuildMenu::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	if (bRebuildPending)
	{
		bRebuildPending = false;
		RebuildLists();
		// Al rehacer las listas se pierde el foco: con mando, vuelve al primer botón.
		if (FirstButton.IsValid() && FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().SetAllUserFocus(FirstButton.ToSharedRef(), EFocusCause::SetDirectly);
		}
	}
}

void SDreamBuildMenu::RebuildLists()
{
	FirstButton.Reset();
	ADreamPlayerCharacter* Player = GetPlayer();
	UDreamBuildComponent* Build = GetBuild();
	if (!Player || !Build || !WeaponList.IsValid())
	{
		return;
	}
	const FSlateFontInfo SmallFont = FCoreStyle::GetDefaultFontStyle("Regular", 13);

	// --- Armas que lleva encima y baúl -------------------------------------------------
	WeaponList->ClearChildren();
	for (UDreamWeaponData* Weapon : Player->WeaponSlots)
	{
		if (Weapon)
		{
			WeaponList->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[ MakeWeaponRow(Weapon) ];
		}
	}
	if (Build->StoredWeapons.Num() > 0)
	{
		WeaponList->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 4.f)
		[
			SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 15)).ColorAndOpacity(BuildMenuWarm)
			.Text(LOCTEXT("ChestTitle", "Toy chest (weighs nothing)"))
		];
		for (UDreamWeaponData* Weapon : Build->StoredWeapons)
		{
			if (Weapon)
			{
				WeaponList->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)[ MakeStoredWeaponRow(Weapon) ];
			}
		}
	}

	// --- Huecos de pegatina ---------------------------------------------------------------
	StickerSlotList->ClearChildren();
	for (int32 Slot = 0; Slot < Build->StickerSlots; ++Slot)
	{
		const UDreamStickerData* Sticker = Build->EquippedStickers.IsValidIndex(Slot) ? Build->EquippedStickers[Slot].Get() : nullptr;
		const FText Label = Sticker
			? FText::Format(LOCTEXT("SlotFullFmt", "{0}. {1}"), FText::AsNumber(Slot + 1), Sticker->DisplayName)
			: FText::Format(LOCTEXT("SlotEmptyFmt", "{0}. (empty)"), FText::AsNumber(Slot + 1));
		StickerSlotList->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 3.f)
		[
			MakeButton(Label, [this, Slot]()
			{
				if (UDreamBuildComponent* B = GetBuild())
				{
					B->UnequipSticker(Slot);
					RequestRebuild();
				}
			})
		];
	}

	// --- Álbum de pegatinas -------------------------------------------------------------------
	StickerList->ClearChildren();
	if (Build->OwnedStickers.Num() == 0)
	{
		StickerList->AddSlot().AutoHeight()
		[
			SNew(STextBlock).Font(SmallFont).ColorAndOpacity(BuildMenuDim).AutoWrapText(true)
			.Text(LOCTEXT("NoStickers", "No stickers yet. They are hidden all over the house."))
		];
	}
	for (UDreamStickerData* Sticker : Build->OwnedStickers)
	{
		if (Sticker)
		{
			StickerList->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)[ MakeStickerRow(Sticker) ];
		}
	}

	if (!FirstButton.IsValid())
	{
		FirstButton = BackButton;
	}
}

TSharedRef<SWidget> SDreamBuildMenu::MakeWeaponRow(UDreamWeaponData* Weapon)
{
	const ADreamPlayerCharacter* Player = GetPlayer();
	const UDreamBuildComponent* Build = GetBuild();
	const bool bInHand = Player && Player->GetEquippedWeapon() == Weapon;
	const FDreamWeaponState State = Build->GetWeaponState(Weapon);
	const FSlateFontInfo SmallFont = FCoreStyle::GetDefaultFontStyle("Regular", 13);

	TWeakObjectPtr<UDreamWeaponData> WeakWeapon = Weapon;

	TSharedRef<SButton> EquipButton = MakeButton(
		bInHand ? FText::Format(LOCTEXT("InHandFmt", "> {0}"), WeaponLabel(Weapon, Build)) : WeaponLabel(Weapon, Build),
		[this, WeakWeapon]()
		{
			ADreamPlayerCharacter* P = GetPlayer();
			if (P && WeakWeapon.IsValid() && !P->IsBusy())
			{
				P->EquipWeapon(WeakWeapon.Get());
				RequestRebuild();
			}
		}, 16);
	if (!FirstButton.IsValid())
	{
		FirstButton = EquipButton;
	}

	// Mejorar
	const int32 UpgradeCost = Build->GetNextUpgradeCost(Weapon);
	const FText UpgradeLabel = State.UpgradeLevel >= DreamBuild::MaxUpgradeLevel
		? LOCTEXT("MaxUpgrade", "Max +10")
		: FText::Format(LOCTEXT("UpgradeBtnFmt", "Upgrade ({0})"), FText::AsNumber(UpgradeCost));
	TSharedRef<SButton> UpgradeButton = MakeButton(UpgradeLabel, [this, WeakWeapon]()
	{
		UDreamBuildComponent* B = GetBuild();
		if (B && WeakWeapon.IsValid())
		{
			LastMessage = B->TryUpgradeWeapon(WeakWeapon.Get())
				? FText::Format(LOCTEXT("Upgraded", "The cat sews it up a little stronger: {0}"), WeaponLabel(WeakWeapon.Get(), B))
				: LOCTEXT("CantUpgrade", "Not enough fragmented reality (or it can't go any further).");
			RequestRebuild();
		}
	}, 13);

	// Cera
	const EDreamInfusion Next = static_cast<EDreamInfusion>(GetNextInfusion(Weapon));
	const FText CrayonLabel = !Weapon->bCanBeInfused
		? LOCTEXT("NoCrayon", "Can't be coloured")
		: (Next == State.Infusion
			? LOCTEXT("NoOtherCrayon", "No other crayons")
			: FText::Format(LOCTEXT("CrayonBtnFmt", "{0} ({1})"), DreamBuild::GetInfusionDisplayName(Next), FText::AsNumber(DreamBuild::GetInfusionCost(Next))));
	TSharedRef<SButton> CrayonButton = MakeButton(CrayonLabel, [this, WeakWeapon, Next]()
	{
		UDreamBuildComponent* B = GetBuild();
		if (B && WeakWeapon.IsValid())
		{
			LastMessage = B->TryInfuseWeapon(WeakWeapon.Get(), Next)
				? FText::Format(LOCTEXT("Infused", "{0}: {1}"), WeaponLabel(WeakWeapon.Get(), B), DreamBuild::GetInfusionDescription(Next))
				: LOCTEXT("CantInfuse", "Can't colour it now.");
			RequestRebuild();
		}
	}, 13);

	// Guardar en el baúl
	TSharedRef<SButton> StoreButton = MakeButton(LOCTEXT("Store", "To chest"), [this, WeakWeapon]()
	{
		UDreamBuildComponent* B = GetBuild();
		if (B && WeakWeapon.IsValid() && B->StoreWeapon(WeakWeapon.Get()))
		{
			LastMessage = FText::GetEmpty();
			RequestRebuild();
		}
	}, 13);

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			EquipButton
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(12.f, 2.f, 0.f, 0.f)
		[
			SNew(STextBlock).Font(SmallFont).ColorAndOpacity(BuildMenuDim).AutoWrapText(true)
			.Text(FText::Format(LOCTEXT("WeaponInfoFmt", "{0} · weight {1}"),
				Weapon->WeaponCategory == EDreamWeaponCategory::Magic ? LOCTEXT("CatMagic", "Magic") : LOCTEXT("CatEnergy", "Energy"),
				Num(Weapon->Weight)))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(12.f, 2.f, 0.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 4.f, 0.f)[ UpgradeButton ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 4.f, 0.f)[ CrayonButton ]
			+ SHorizontalBox::Slot().AutoWidth()[ StoreButton ]
		];
}

TSharedRef<SWidget> SDreamBuildMenu::MakeStoredWeaponRow(UDreamWeaponData* Weapon)
{
	TWeakObjectPtr<UDreamWeaponData> WeakWeapon = Weapon;
	return MakeButton(FText::Format(LOCTEXT("TakeFmt", "Take: {0}"), WeaponLabel(Weapon, GetBuild())), [this, WeakWeapon]()
	{
		UDreamBuildComponent* B = GetBuild();
		if (B && WeakWeapon.IsValid() && B->TakeStoredWeapon(WeakWeapon.Get()))
		{
			LastMessage = FText::GetEmpty();
			RequestRebuild();
		}
	}, 14);
}

TSharedRef<SWidget> SDreamBuildMenu::MakeStickerRow(UDreamStickerData* Sticker)
{
	const UDreamBuildComponent* Build = GetBuild();
	const bool bEquipped = Build && Build->IsStickerEquipped(Sticker);

	TArray<FText> Effects;
	for (const FDreamModifier& Mod : Sticker->Modifiers)
	{
		Effects.Add(DreamBuild::FormatModifier(Mod));
	}

	TWeakObjectPtr<UDreamStickerData> WeakSticker = Sticker;
	TSharedRef<SButton> Button = SNew(SButton)
		.ContentPadding(FMargin(10.f, 4.f))
		.OnClicked_Lambda([this, WeakSticker]()
		{
			UDreamBuildComponent* B = GetBuild();
			if (!B || !WeakSticker.IsValid())
			{
				return FReply::Handled();
			}
			if (B->IsStickerEquipped(WeakSticker.Get()))
			{
				// Ya puesta: se despega.
				for (int32 Slot = 0; Slot < B->EquippedStickers.Num(); ++Slot)
				{
					if (B->EquippedStickers[Slot].Get() == WeakSticker.Get())
					{
						B->UnequipSticker(Slot);
					}
				}
			}
			else if (B->StickerSlots > 0)
			{
				// Al primer hueco libre; si no hay, sustituye a la del último.
				int32 Target = B->StickerSlots - 1;
				for (int32 Slot = 0; Slot < B->StickerSlots; ++Slot)
				{
					if (!B->EquippedStickers.IsValidIndex(Slot) || !B->EquippedStickers[Slot])
					{
						Target = Slot;
						break;
					}
				}
				B->EquipSticker(WeakSticker.Get(), Target);
			}
			RequestRebuild();
			return FReply::Handled();
		})
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
				.ColorAndOpacity(bEquipped ? BuildMenuGood : BuildMenuText)
				.Text(bEquipped ? FText::Format(LOCTEXT("StickerOnFmt", "* {0}"), Sticker->DisplayName) : Sticker->DisplayName)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12)).ColorAndOpacity(BuildMenuDim).AutoWrapText(true)
				.Text(FText::Join(FText::FromString(TEXT(", ")), Effects))
			]
		];
	return Button;
}

uint8 SDreamBuildMenu::GetNextInfusion(const UDreamWeaponData* Weapon) const
{
	const UDreamBuildComponent* Build = GetBuild();
	if (!Build || !Weapon)
	{
		return static_cast<uint8>(EDreamInfusion::Standard);
	}
	const int32 Count = static_cast<int32>(EDreamInfusion::MAX);
	const int32 Current = static_cast<int32>(Build->GetWeaponState(Weapon).Infusion);
	for (int32 Step = 1; Step < Count; ++Step)
	{
		const EDreamInfusion Candidate = static_cast<EDreamInfusion>((Current + Step) % Count);
		if (Build->IsInfusionUnlocked(Candidate))
		{
			return static_cast<uint8>(Candidate);
		}
	}
	return static_cast<uint8>(Current);
}

// --- Resumen ---------------------------------------------------------------------------

FText SDreamBuildMenu::GetLoadText() const
{
	const UDreamBuildComponent* Build = GetBuild();
	if (!Build)
	{
		return FText::GetEmpty();
	}
	return FText::Format(LOCTEXT("LoadFmt", "Equip load {0} / {1} ({2})"), Num(Build->GetEquipLoad()), Num(Build->GetMaxEquipLoad()),
		DreamBuild::GetEquipLoadDisplayName(Build->GetLoadClass()));
}

FText SDreamBuildMenu::GetWeaponSummaryText() const
{
	const ADreamPlayerCharacter* Player = GetPlayer();
	const UDreamBuildComponent* Build = GetBuild();
	if (!Player || !Build)
	{
		return FText::GetEmpty();
	}
	const UDreamWeaponData* Weapon = Player->GetEquippedWeapon();
	const FDreamStatBlock& Stats = Player->Attributes->Stats;
	const FDreamOutgoingHit Light = Build->ComputeWeaponHit(Weapon, false, Stats);
	const FDreamOutgoingHit Heavy = Build->ComputeWeaponHit(Weapon, true, Stats);

	TArray<FText> Lines;
	Lines.Add(WeaponLabel(Weapon, Build));
	Lines.Add(FText::Format(LOCTEXT("SumLight", "Light {0}  (energy {1} / magic {2})"),
		FText::AsNumber(FMath::RoundToInt(Light.GetTotalDamage())), FText::AsNumber(FMath::RoundToInt(Light.EnergyDamage)), FText::AsNumber(FMath::RoundToInt(Light.MagicDamage))));
	Lines.Add(FText::Format(LOCTEXT("SumHeavy", "Heavy {0}"), FText::AsNumber(FMath::RoundToInt(Heavy.GetTotalDamage()))));
	Lines.Add(FText::Format(LOCTEXT("SumPush", "Knockback {0} · Poise damage {1}"),
		FText::AsNumber(FMath::RoundToInt(Light.Knockback)), FText::AsNumber(FMath::RoundToInt(Light.PoiseDamage))));
	Lines.Add(FText::Format(LOCTEXT("SumSpeed", "Attack speed {0}"), Pct(Build->GetAttackSpeed(Weapon))));

	if (Weapon)
	{
		const EDreamInfusion Infusion = Build->GetWeaponState(Weapon).Infusion;
		TArray<FText> Grades;
		TArray<FText> Reqs;
		for (int32 Index = 0; Index < static_cast<int32>(EDreamStat::MAX); ++Index)
		{
			const EDreamStat Stat = static_cast<EDreamStat>(Index);
			const EDreamScalingGrade Grade = Weapon->GetInfusedScalingGrade(Stat, Infusion);
			if (Grade != EDreamScalingGrade::None)
			{
				Grades.Add(FText::Format(LOCTEXT("GradeFmt", "{0} {1}"), DreamStats::GetStatDisplayName(Stat), DreamBuild::GetGradeLetter(Grade)));
			}
			if (const int32* Req = Weapon->Requirements.Find(Stat))
			{
				const bool bMet = Stats.Get(Stat) >= *Req;
				Reqs.Add(FText::Format(bMet ? LOCTEXT("ReqFmt", "{0} {1}") : LOCTEXT("ReqMissingFmt", "{0} {1} (!)"),
					DreamStats::GetStatDisplayName(Stat), FText::AsNumber(*Req)));
			}
		}
		Lines.Add(FText::Format(LOCTEXT("SumScaling", "Scaling: {0}"), Grades.Num() > 0 ? FText::Join(FText::FromString(TEXT(" · ")), Grades) : FText::FromString(TEXT("-"))));
		if (Reqs.Num() > 0)
		{
			Lines.Add(FText::Format(LOCTEXT("SumReqs", "Requires: {0}"), FText::Join(FText::FromString(TEXT(" · ")), Reqs)));
		}
		if (!Weapon->Description.IsEmpty())
		{
			Lines.Add(Weapon->Description);
		}
	}
	return JoinLines(Lines);
}

FText SDreamBuildMenu::GetDefenseSummaryText() const
{
	const ADreamPlayerCharacter* Player = GetPlayer();
	if (!Player)
	{
		return FText::GetEmpty();
	}
	const UDreamAttributeComponent* A = Player->Attributes;
	const UDreamPajamaData* Pajama = Player->GetEquippedPajama();

	TArray<FText> Lines;
	Lines.Add(Pajama ? Pajama->DisplayName : LOCTEXT("NoPajama", "No pajamas"));
	Lines.Add(FText::Format(LOCTEXT("DefDamage", "Damage taken {0}"), Pct(A->DamageTakenMultiplier)));
	Lines.Add(FText::Format(LOCTEXT("DefAbs", "Absorption: energy {0} · magic {1}"), Pct(A->EnergyAbsorption), Pct(A->MagicAbsorption)));
	Lines.Add(FText::Format(LOCTEXT("DefPoise", "Poise {0} · Push resistance {1}"), Num(A->MaxPoise), Pct(Player->KnockbackResistance)));
	Lines.Add(FText::Format(LOCTEXT("DefRoll", "Roll {0} m · {1} s invulnerable"), Num(Player->DodgeDistance / 100.f), Num(Player->DodgeInvulnerability)));
	Lines.Add(FText::Format(LOCTEXT("DefRegen", "Stamina {0}/s · Lucidity {1}/s"), Num(A->StaminaRegenPerSecond), Num(A->LucidityRegenPerSecond)));
	return JoinLines(Lines);
}

FText SDreamBuildMenu::GetEffectsSummaryText() const
{
	const UDreamBuildComponent* Build = GetBuild();
	if (!Build)
	{
		return FText::GetEmpty();
	}
	TArray<FText> Lines;
	for (int32 Index = 0; Index < static_cast<int32>(EDreamModifier::MAX); ++Index)
	{
		const EDreamModifier Type = static_cast<EDreamModifier>(Index);
		const float Total = Build->GetModifierTotal(Type);
		if (!FMath::IsNearlyZero(Total, 0.001f))
		{
			Lines.Add(DreamBuild::FormatModifier(FDreamModifier(Type, Total)));
		}
	}
	if (Lines.Num() == 0)
	{
		return LOCTEXT("NoEffects", "Nothing special yet.");
	}
	return JoinLines(Lines);
}

// --- Entrada -------------------------------------------------------------------------

FReply SDreamBuildMenu::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{
	const TSharedPtr<SButton> Target = FirstButton.IsValid() ? FirstButton : BackButton;
	if (Target.IsValid())
	{
		return FReply::Handled().SetUserFocus(Target.ToSharedRef(), EFocusCause::SetDirectly);
	}
	return FReply::Handled();
}

FReply SDreamBuildMenu::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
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
