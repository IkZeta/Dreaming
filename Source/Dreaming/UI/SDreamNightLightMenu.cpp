#include "UI/SDreamNightLightMenu.h"

#include "Characters/DreamPlayerCharacter.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformTime.h"
#include "Styling/CoreStyle.h"
#include "UI/DreamHUD.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "World/DreamNightLight.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "DreamNightLightMenu"

namespace
{
	const FLinearColor LightText(0.95f, 0.92f, 0.85f);
	const FLinearColor LightDim(0.6f, 0.58f, 0.55f);
	const FLinearColor LightWarm(1.f, 0.82f, 0.5f);
}

void SDreamNightLightMenu::Construct(const FArguments& InArgs)
{
	OwnerHUD = InArgs._OwnerHUD;

	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 28);
	const FSlateFontInfo BodyFont = FCoreStyle::GetDefaultFontStyle("Regular", 16);

	TSharedRef<SButton> RestButton = MakeOption(LOCTEXT("Rest", "Rest"), [this]()
	{
		ADreamHUD* HUD = OwnerHUD.Get();
		ADreamPlayerCharacter* Player = HUD ? HUD->GetDreamPlayer() : nullptr;
		if (Player && Player->RestAtNightLight())
		{
			LastRestTime = FPlatformTime::Seconds();
		}
	});
	FirstButton = RestButton;

	ChildSlot
	.HAlign(HAlign_Center)
	.VAlign(VAlign_Center)
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(0.04f, 0.03f, 0.06f, 0.9f))
		.Padding(FMargin(36.f, 28.f))
		[
			SNew(SBox)
			.WidthOverride(420.f)
			[
				SAssignNew(PageSwitcher, SWidgetSwitcher)
				.WidgetIndex(0)
				// Página 0: opciones
				+ SWidgetSwitcher::Slot()
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Font(TitleFont).ColorAndOpacity(LightWarm)
						.Text_Lambda([this]()
						{
							const ADreamHUD* HUD = OwnerHUD.Get();
							const ADreamPlayerCharacter* Player = HUD ? HUD->GetDreamPlayer() : nullptr;
							const ADreamNightLight* Light = Player ? Player->GetCurrentNightLight() : nullptr;
							return Light ? Light->GetDisplayName() : LOCTEXT("Title", "Night light");
						})
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 18.f)
					[
						SNew(STextBlock).Font(BodyFont).ColorAndOpacity(LightDim).AutoWrapText(true)
						.Text(LOCTEXT("Subtitle", "A small warm glow. Nothing bad can happen here."))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f)
					[
						RestButton
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f)
					[
						MakeOption(LOCTEXT("LevelUp", "Level up"), [this]()
						{
							if (ADreamHUD* HUD = OwnerHUD.Get())
							{
								HUD->OpenLevelUpPage();
							}
						})
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f)
					[
						MakeOption(LOCTEXT("Equipment", "Equipment"), [this]()
						{
							if (ADreamHUD* HUD = OwnerHUD.Get())
							{
								HUD->OpenEquipmentPage();
							}
						})
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f)
					[
						SAssignNew(TravelButton, SButton)
						.ContentPadding(FMargin(16.f, 8.f))
						.IsEnabled_Lambda([this]() { return CanTravel(); })
						.OnClicked_Lambda([this]()
						{
							OpenTravelPage();
							return FReply::Handled();
						})
						[
							SNew(STextBlock)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 18))
							.Text(LOCTEXT("Travel", "Travel"))
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f)
					[
						MakeOption(LOCTEXT("StandUp", "Stand up"), [this]()
						{
							if (ADreamHUD* HUD = OwnerHUD.Get())
							{
								HUD->CloseNightLightMenu();
							}
						})
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)
					[
						SNew(STextBlock).Font(BodyFont).ColorAndOpacity(LightWarm).AutoWrapText(true)
						.Text_Lambda([this]()
						{
							return FPlatformTime::Seconds() - LastRestTime < 4.0
								? LOCTEXT("Rested", "You feel rested. The dream rearranges itself around you...")
								: FText::GetEmpty();
						})
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
					[
						SNew(STextBlock).Font(BodyFont).ColorAndOpacity(LightDim)
						.Text_Lambda([this]()
						{
							const ADreamHUD* HUD = OwnerHUD.Get();
							return FText::Format(LOCTEXT("BackHint", "[{0}] Stand up"), HUD ? HUD->GetKeyLabel(TEXT("Back")) : FText::GetEmpty());
						})
					]
				]
				// Página 1: viajar
				+ SWidgetSwitcher::Slot()
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Font(TitleFont).ColorAndOpacity(LightWarm)
						.Text(LOCTEXT("TravelTitle", "Travel"))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 18.f)
					[
						SNew(STextBlock).Font(BodyFont).ColorAndOpacity(LightDim).AutoWrapText(true)
						.Text(LOCTEXT("TravelSubtitle", "Close your eyes and wake up next to another night light you've switched on."))
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SAssignNew(TravelList, SVerticalBox)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)
					[
						SNew(STextBlock).Font(BodyFont).ColorAndOpacity(LightDim)
						.Text_Lambda([this]()
						{
							const ADreamHUD* HUD = OwnerHUD.Get();
							return FText::Format(LOCTEXT("TravelBackHint", "[{0}] Back"), HUD ? HUD->GetKeyLabel(TEXT("Back")) : FText::GetEmpty());
						})
					]
				]
			]
		]
	];
}

bool SDreamNightLightMenu::CanTravel() const
{
	const ADreamHUD* HUD = OwnerHUD.Get();
	const ADreamPlayerCharacter* Player = HUD ? HUD->GetDreamPlayer() : nullptr;
	if (!Player || Player->IsTravelling())
	{
		return false;
	}
	const ADreamNightLight* Current = Player->GetCurrentNightLight();
	for (const ADreamNightLight* Light : ADreamNightLight::GetLitNightLights(Player))
	{
		if (Light != Current)
		{
			return true;
		}
	}
	return false;
}

void SDreamNightLightMenu::OpenTravelPage()
{
	ADreamHUD* HUD = OwnerHUD.Get();
	ADreamPlayerCharacter* Player = HUD ? HUD->GetDreamPlayer() : nullptr;
	if (!Player || !TravelList.IsValid() || !PageSwitcher.IsValid())
	{
		return;
	}

	TravelList->ClearChildren();
	FirstTravelButton.Reset();
	const ADreamNightLight* Current = Player->GetCurrentNightLight();
	for (ADreamNightLight* Light : ADreamNightLight::GetLitNightLights(Player))
	{
		if (Light == Current)
		{
			continue;
		}
		const TWeakObjectPtr<ADreamNightLight> WeakLight(Light);
		TSharedRef<SButton> Button = MakeOption(Light->GetDisplayName(), [this, WeakLight]()
		{
			ADreamHUD* OwnerHUDPtr = OwnerHUD.Get();
			ADreamPlayerCharacter* Traveller = OwnerHUDPtr ? OwnerHUDPtr->GetDreamPlayer() : nullptr;
			if (Traveller && Traveller->TravelToNightLight(WeakLight.Get()))
			{
				LastRestTime = FPlatformTime::Seconds() + Traveller->TravelFadeSeconds * 0.5f;
				CloseTravelPage();
			}
		});
		if (!FirstTravelButton.IsValid())
		{
			FirstTravelButton = Button;
		}
		TravelList->AddSlot().AutoHeight().Padding(0.f, 3.f)[Button];
	}

	PageSwitcher->SetActiveWidgetIndex(1);
	if (FirstTravelButton.IsValid())
	{
		FSlateApplication::Get().SetAllUserFocus(FirstTravelButton, EFocusCause::SetDirectly);
	}
}

void SDreamNightLightMenu::CloseTravelPage()
{
	if (PageSwitcher.IsValid())
	{
		PageSwitcher->SetActiveWidgetIndex(0);
	}
	if (TravelButton.IsValid() && TravelButton->IsEnabled())
	{
		FSlateApplication::Get().SetAllUserFocus(TravelButton, EFocusCause::SetDirectly);
	}
	else if (FirstButton.IsValid())
	{
		FSlateApplication::Get().SetAllUserFocus(FirstButton, EFocusCause::SetDirectly);
	}
}

TSharedRef<SButton> SDreamNightLightMenu::MakeOption(const FText& Label, TFunction<void()> OnPressed)
{
	return SNew(SButton)
		.ContentPadding(FMargin(16.f, 8.f))
		.OnClicked_Lambda([OnPressed]()
		{
			OnPressed();
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 18))
			.Text(Label)
		];
}

FReply SDreamNightLightMenu::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{
	if (FirstButton.IsValid())
	{
		return FReply::Handled().SetUserFocus(FirstButton.ToSharedRef(), EFocusCause::SetDirectly);
	}
	return FReply::Handled();
}

FReply SDreamNightLightMenu::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::Escape || Key == EKeys::BackSpace || Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Gamepad_Special_Right)
	{
		// En la página de viaje, atrás vuelve a las opciones.
		if (PageSwitcher.IsValid() && PageSwitcher->GetActiveWidgetIndex() == 1)
		{
			CloseTravelPage();
			return FReply::Handled();
		}
		if (ADreamHUD* HUD = OwnerHUD.Get())
		{
			HUD->CloseNightLightMenu();
		}
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

#undef LOCTEXT_NAMESPACE
