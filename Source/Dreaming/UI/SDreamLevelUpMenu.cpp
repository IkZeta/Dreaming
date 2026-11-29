#include "UI/SDreamLevelUpMenu.h"

#include "Characters/DreamPlayerCharacter.h"
#include "Combat/DreamAttributeComponent.h"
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
}

void SDreamLevelUpMenu::Construct(const FArguments& InArgs)
{
	OwnerHUD = InArgs._OwnerHUD;

	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 28);
	const FSlateFontInfo BodyFont = FCoreStyle::GetDefaultFontStyle("Regular", 16);
	const FSlateFontInfo BoldFont = FCoreStyle::GetDefaultFontStyle("Bold", 16);

	TSharedRef<SVerticalBox> StatList = SNew(SVerticalBox);
	for (int32 Index = 0; Index < static_cast<int32>(EDreamStat::MAX); ++Index)
	{
		StatList->AddSlot().AutoHeight().Padding(0.f, 3.f)
		[
			MakeStatRow(static_cast<EDreamStat>(Index))
		];
	}

	auto Attr = [this]() -> UDreamAttributeComponent*
	{
		const ADreamHUD* HUD = OwnerHUD.Get();
		const ADreamPlayerCharacter* Player = HUD ? HUD->GetDreamPlayer() : nullptr;
		return Player ? Player->Attributes.Get() : nullptr;
	};

	ChildSlot
	.HAlign(HAlign_Center)
	.VAlign(VAlign_Center)
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(0.03f, 0.03f, 0.08f, 0.92f))
		.Padding(FMargin(36.f, 28.f))
		[
			SNew(SBox)
			.WidthOverride(560.f)
			[
				SNew(SVerticalBox)

				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
				[
					SNew(STextBlock).Font(TitleFont).ColorAndOpacity(MenuWarm)
					.Text(LOCTEXT("Title", "Night light"))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)
				[
					SNew(STextBlock).Font(BodyFont).ColorAndOpacity(MenuDim)
					.Text(LOCTEXT("Subtitle", "Rest here and grow stronger. The dream will remember."))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Font(BoldFont).ColorAndOpacity(MenuText)
					.Text_Lambda([this]() { return FText::Format(LOCTEXT("LevelFmt", "Level {0}"), FText::AsNumber(GetLevel())); })
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Font(BodyFont).ColorAndOpacity(MenuText)
					.Text_Lambda([this]() { return FText::Format(LOCTEXT("RealityFmt", "Fragmented reality: {0}"), FText::AsNumber(GetReality())); })
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
				[
					SNew(STextBlock).Font(BodyFont)
					.ColorAndOpacity_Lambda([this]() { return FSlateColor(CanAffordLevel() ? MenuWarm : MenuDim); })
					.Text_Lambda([this]() { return FText::Format(LOCTEXT("CostFmt", "Next level costs: {0}"), FText::AsNumber(GetCost())); })
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					StatList
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)
				[
					SNew(STextBlock).Font(BodyFont).ColorAndOpacity(MenuDim)
					.Text_Lambda([Attr]()
					{
						const UDreamAttributeComponent* A = Attr();
						if (!A) { return FText::GetEmpty(); }
						return FText::Format(LOCTEXT("DerivedFmt", "Health {0}   ·   Stamina {1}   ·   Lucidity {2}"),
							FText::AsNumber(FMath::RoundToInt(A->GetMaxHealth())),
							FText::AsNumber(FMath::RoundToInt(A->GetMaxStamina())),
							FText::AsNumber(FMath::RoundToInt(A->GetMaxLucidity())));
					})
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 18.f, 0.f, 0.f)
				[
					SNew(SButton)
					.ContentPadding(FMargin(16.f, 6.f))
					.OnClicked_Lambda([this]()
					{
						if (ADreamHUD* HUD = OwnerHUD.Get())
						{
							HUD->CloseLevelUpMenu();
						}
						return FReply::Handled();
					})
					[
						SNew(STextBlock).Font(BoldFont)
						.Text_Lambda([this]()
						{
							const ADreamHUD* HUD = OwnerHUD.Get();
							return FText::Format(LOCTEXT("LeaveFmt", "[{0}] Leave"), HUD ? HUD->GetKeyLabel(TEXT("Back")) : FText::GetEmpty());
						})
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

	TSharedPtr<SButton> Button;

	TSharedRef<SWidget> Row =
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(BodyFont).ColorAndOpacity(MenuText)
			.Text(DreamStats::GetStatDisplayName(Stat))
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 0.f)
		[
			SNew(SBox).WidthOverride(48.f).HAlign(HAlign_Right)
			[
				SNew(STextBlock).Font(BoldFont).ColorAndOpacity(MenuText)
				.Text_Lambda([this, Stat]()
				{
					const ADreamHUD* HUD = OwnerHUD.Get();
					const ADreamPlayerCharacter* Player = HUD ? HUD->GetDreamPlayer() : nullptr;
					return FText::AsNumber(Player ? Player->Attributes->GetStat(Stat) : 0);
				})
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SAssignNew(Button, SButton)
			.ContentPadding(FMargin(14.f, 2.f))
			.IsEnabled_Lambda([this, Stat]()
			{
				const ADreamHUD* HUD = OwnerHUD.Get();
				const ADreamPlayerCharacter* Player = HUD ? HUD->GetDreamPlayer() : nullptr;
				return Player && CanAffordLevel() && Player->Attributes->CanRaiseStat(Stat);
			})
			.OnClicked_Lambda([this, Stat]()
			{
				if (ADreamHUD* HUD = OwnerHUD.Get())
				{
					HUD->RequestLevelUp(Stat);
				}
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Font(BoldFont).Text(FText::FromString(TEXT("+")))
			]
		];

	if (!FirstButton.IsValid())
	{
		FirstButton = Button;
	}
	return Row;
}

FReply SDreamLevelUpMenu::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{
	// Al abrir, el foco va al primer botón para poder navegar con mando o teclado.
	if (FirstButton.IsValid())
	{
		return FReply::Handled().SetUserFocus(FirstButton.ToSharedRef(), EFocusCause::SetDirectly);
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
			HUD->CloseLevelUpMenu();
		}
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

int32 SDreamLevelUpMenu::GetLevel() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	const ADreamPlayerCharacter* Player = HUD ? HUD->GetDreamPlayer() : nullptr;
	return Player ? Player->Attributes->Level : 0;
}

int32 SDreamLevelUpMenu::GetReality() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	const ADreamPlayerCharacter* Player = HUD ? HUD->GetDreamPlayer() : nullptr;
	return Player ? Player->GetReality() : 0;
}

int32 SDreamLevelUpMenu::GetCost() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	const ADreamPlayerCharacter* Player = HUD ? HUD->GetDreamPlayer() : nullptr;
	return Player ? Player->GetNextLevelCost() : 0;
}

bool SDreamLevelUpMenu::CanAffordLevel() const
{
	return GetReality() >= GetCost() && GetCost() > 0;
}

#undef LOCTEXT_NAMESPACE
