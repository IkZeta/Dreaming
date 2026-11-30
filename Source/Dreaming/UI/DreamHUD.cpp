#include "UI/DreamHUD.h"

#include "Characters/DreamEnemyCharacter.h"
#include "Characters/DreamPlayerCharacter.h"
#include "Combat/DreamAttributeComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "UI/DreamInputDeviceTracker.h"
#include "UI/SDreamHUDWidget.h"
#include "UI/SDreamLevelUpMenu.h"
#include "UI/SDreamNightLightMenu.h"
#include "World/DreamNightLight.h"
#include "Widgets/SWeakWidget.h"

#define LOCTEXT_NAMESPACE "DreamHUD"

ADreamHUD::ADreamHUD()
{
	PrimaryActorTick.bCanEverTick = true;
}

ADreamPlayerCharacter* ADreamHUD::GetDreamPlayer() const
{
	return PlayerOwner ? Cast<ADreamPlayerCharacter>(PlayerOwner->GetPawn()) : nullptr;
}

bool ADreamHUD::IsUsingGamepad() const
{
	return InputTracker.IsValid() && InputTracker->IsUsingGamepad();
}

FText ADreamHUD::GetKeyLabel(FName ActionId) const
{
	const bool bPad = IsUsingGamepad();

	// Los nombres de botones de mando son genéricos (Xbox / PlayStation).
	if (ActionId == TEXT("Interact"))		{ return bPad ? LOCTEXT("PadA", "A / Cross") : FText::FromString(TEXT("F")); }
	if (ActionId == TEXT("Heal"))			{ return bPad ? LOCTEXT("PadX", "X / Square") : FText::FromString(TEXT("R")); }
	if (ActionId == TEXT("SwitchWeapon"))	{ return bPad ? LOCTEXT("PadRight", "D-pad Right") : FText::FromString(TEXT("Tab")); }
	if (ActionId == TEXT("Move"))			{ return bPad ? LOCTEXT("PadLeftStick", "Left stick") : FText::FromString(TEXT("WASD")); }
	if (ActionId == TEXT("Look"))			{ return bPad ? LOCTEXT("PadRightStick", "Right stick") : LOCTEXT("KeyMouse", "Mouse"); }
	if (ActionId == TEXT("Attack"))			{ return bPad ? LOCTEXT("PadRB", "RB / R1") : LOCTEXT("KeyLMB", "Left click"); }
	if (ActionId == TEXT("Heavy"))			{ return bPad ? LOCTEXT("PadRT", "RT / R2") : LOCTEXT("KeyHoldLMB", "Hold left click"); }
	if (ActionId == TEXT("Block"))			{ return bPad ? LOCTEXT("PadLB", "LB / L1") : LOCTEXT("KeyRMB", "Right click"); }
	if (ActionId == TEXT("Special"))		{ return bPad ? LOCTEXT("PadLT", "LT / L2") : LOCTEXT("KeySpace", "Space"); }
	if (ActionId == TEXT("Dodge"))			{ return bPad ? LOCTEXT("PadBDodge", "B / Circle") : FText::FromString(TEXT("Shift")); }
	if (ActionId == TEXT("LockOn"))			{ return bPad ? LOCTEXT("PadR3", "R3") : LOCTEXT("KeyLockOn", "Q / Middle click"); }
	if (ActionId == TEXT("Back"))			{ return bPad ? LOCTEXT("PadB", "B / Circle") : LOCTEXT("KeyBack", "Esc / Backspace"); }
	return FText::GetEmpty();
}

void ADreamHUD::BeginPlay()
{
	Super::BeginPlay();

	if (!PlayerOwner || !PlayerOwner->IsLocalController())
	{
		return;
	}

	if (FSlateApplication::IsInitialized())
	{
		InputTracker = MakeShared<FDreamInputDeviceTracker>();
		FSlateApplication::Get().RegisterInputPreProcessor(InputTracker);
	}

	if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		HUDWidget = SNew(SDreamHUDWidget).OwnerHUD(this);
		Viewport->AddViewportWidgetContent(HUDWidget.ToSharedRef(), 0);
	}
}

void ADreamHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr)
	{
		if (HUDWidget.IsValid())
		{
			Viewport->RemoveViewportWidgetContent(HUDWidget.ToSharedRef());
		}
		if (LightMenuWidget.IsValid())
		{
			Viewport->RemoveViewportWidgetContent(LightMenuWidget.ToSharedRef());
		}
	}
	HUDWidget.Reset();
	LightMenuWidget.Reset();
	LightPage = EDreamLightMenuPage::None;

	if (InputTracker.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(InputTracker);
	}
	InputTracker.Reset();

	Super::EndPlay(EndPlayReason);
}

void ADreamHUD::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	CatLineTimeLeft = FMath::Max(CatLineTimeLeft - DeltaSeconds, 0.f);

	const ADreamPlayerCharacter* Player = GetDreamPlayer();
	const bool bAtLight = Player && Player->IsAtNightLight() && !Player->IsDead();
	const bool bMenuOpen = LightPage != EDreamLightMenuPage::None;

	if (bAtLight && !bMenuOpen)
	{
		ShowLightPage(EDreamLightMenuPage::Options);
	}
	else if (!bAtLight && bMenuOpen)
	{
		// Se ha levantado por otra vía (p. ej. ha muerto): cerramos sin más.
		SetCatAtLight(false);
		ShowLightPage(EDreamLightMenuPage::None);
	}

	// Con el menú abierto, el cursor solo se ve si se usa el ratón.
	if (LightPage != EDreamLightMenuPage::None && PlayerOwner)
	{
		PlayerOwner->SetShowMouseCursor(!IsUsingGamepad());
	}
}

void ADreamHUD::RemoveLightWidget()
{
	if (LightMenuWidget.IsValid())
	{
		if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
		{
			Viewport->RemoveViewportWidgetContent(LightMenuWidget.ToSharedRef());
		}
	}
	LightMenuWidget.Reset();
}

void ADreamHUD::SetCatAtLight(bool bPresent) const
{
	const ADreamPlayerCharacter* Player = GetDreamPlayer();
	if (ADreamNightLight* Light = Player ? Player->GetCurrentNightLight() : nullptr)
	{
		Light->SetCatPresent(bPresent);
	}
}

void ADreamHUD::ShowLightPage(EDreamLightMenuPage Page)
{
	RemoveLightWidget();
	LightPage = Page;

	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (Page == EDreamLightMenuPage::None || !Viewport || !PlayerOwner)
	{
		LightPage = EDreamLightMenuPage::None;
		if (PlayerOwner)
		{
			PlayerOwner->SetInputMode(FInputModeGameOnly());
			PlayerOwner->SetShowMouseCursor(false);
		}
		return;
	}

	if (Page == EDreamLightMenuPage::LevelUp)
	{
		LightMenuWidget = SNew(SDreamLevelUpMenu).OwnerHUD(this);
	}
	else
	{
		LightMenuWidget = SNew(SDreamNightLightMenu).OwnerHUD(this);
	}
	Viewport->AddViewportWidgetContent(LightMenuWidget.ToSharedRef(), 10);

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(LightMenuWidget);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PlayerOwner->SetInputMode(InputMode);
	PlayerOwner->SetShowMouseCursor(!IsUsingGamepad());
}

void ADreamHUD::OpenLevelUpPage()
{
	SetCatAtLight(true);
	ShowLightPage(EDreamLightMenuPage::LevelUp);
}

void ADreamHUD::BackToNightLightOptions()
{
	SetCatAtLight(false);
	ShowLightPage(EDreamLightMenuPage::Options);
}

void ADreamHUD::CloseNightLightMenu()
{
	if (LightPage == EDreamLightMenuPage::None)
	{
		return;
	}
	SetCatAtLight(false);
	ShowLightPage(EDreamLightMenuPage::None);

	if (ADreamPlayerCharacter* Player = GetDreamPlayer())
	{
		Player->LeaveNightLight();
	}
}

void ADreamHUD::ShowCatLine(const FText& InLine, float Duration)
{
	CatLine = InLine;
	CatLineTimeLeft = FMath::Max(Duration, 1.f);
}

FText ADreamHUD::FormatWithKeys(const FText& InText) const
{
	FFormatNamedArguments Args;
	for (const TCHAR* Id : { TEXT("Move"), TEXT("Look"), TEXT("Attack"), TEXT("Heavy"), TEXT("Dodge"), TEXT("Interact"),
							 TEXT("Heal"), TEXT("LockOn"), TEXT("Switch"), TEXT("Block"), TEXT("Special") })
	{
		const FName ActionId = FCString::Strcmp(Id, TEXT("Switch")) == 0 ? FName(TEXT("SwitchWeapon")) : FName(Id);
		Args.Add(Id, FText::Format(LOCTEXT("KeyBracketFmt", "[{0}]"), GetKeyLabel(ActionId)));
	}
	return FText::Format(InText, Args);
}

FText ADreamHUD::GetCatLineText() const
{
	return CatLineTimeLeft > 0.f ? FormatWithKeys(CatLine) : FText::GetEmpty();
}

void ADreamHUD::SetTutorialObjective(const FText& InObjective)
{
	TutorialObjective = InObjective;
	bTutorialObjectiveDone = false;
}

void ADreamHUD::CompleteTutorialObjective()
{
	bTutorialObjectiveDone = true;
}

void ADreamHUD::ClearTutorialObjective()
{
	TutorialObjective = FText::GetEmpty();
	bTutorialObjectiveDone = false;
}

FText ADreamHUD::GetTutorialObjectiveText() const
{
	if (TutorialObjective.IsEmpty())
	{
		return FText::GetEmpty();
	}
	return FText::Format(LOCTEXT("ObjectiveFmt", "{0}  {1}"),
		FText::FromString(bTutorialObjectiveDone ? TEXT("\u2714") : TEXT("\u25C6")), FormatWithKeys(TutorialObjective));
}

void ADreamHUD::RequestLevelUp(EDreamStat Stat)
{
	if (ADreamPlayerCharacter* Player = GetDreamPlayer())
	{
		Player->TryLevelUp(Stat);
	}
}

bool ADreamHUD::RequestConfirmLevelUp(const FDreamStatBlock& NewStats)
{
	ADreamPlayerCharacter* Player = GetDreamPlayer();
	if (!Player)
	{
		return false;
	}
	const bool bHadEyeDrops = Player->HasEyeDrops();
	if (!Player->TryConfirmLevelUp(NewStats))
	{
		return false;
	}
	if (!bHadEyeDrops && Player->HasEyeDrops())
	{
		ShowCatLine(LOCTEXT("CatEyeDrops", "You did well. Here, take these eye drops: when the dream gets blurry, use them with {Heal} to recover. They refill every time you rest by a night light."), 12.f);
	}
	return true;
}

// --- Canvas: barras sobre enemigos y objetivo fijado ----------------------------

void ADreamHUD::DrawHUD()
{
	Super::DrawHUD();

	if (bShowEnemyBars)
	{
		DrawEnemyBars();
	}
	DrawLockOnMarker();
}

void ADreamHUD::DrawEnemyBars()
{
	const ADreamPlayerCharacter* Player = GetDreamPlayer();
	if (!Player || !PlayerOwner)
	{
		return;
	}

	FVector CamLoc;
	FRotator CamRot;
	PlayerOwner->GetPlayerViewPoint(CamLoc, CamRot);
	const FVector CamDir = CamRot.Vector();

	for (TActorIterator<ADreamEnemyCharacter> It(GetWorld()); It; ++It)
	{
		const ADreamEnemyCharacter* Enemy = *It;
		if (!Enemy || Enemy->IsDead() || Enemy->IsHidden())
		{
			continue;
		}

		const FVector WorldPos = Enemy->GetActorLocation() + FVector(0.f, 0.f, Enemy->GetSimpleCollisionHalfHeight() + 30.f);
		if (FVector::Dist(WorldPos, Player->GetActorLocation()) > EnemyBarRange
			|| FVector::DotProduct(WorldPos - CamLoc, CamDir) <= 0.f)
		{
			continue;
		}

		FVector2D Screen;
		if (!PlayerOwner->ProjectWorldLocationToScreen(WorldPos, Screen))
		{
			continue;
		}

		const UDreamAttributeComponent* A = Enemy->Attributes;
		const float Width = 90.f;
		const float X = Screen.X - Width * 0.5f;
		const float Y = Screen.Y;

		// Vida (los acorazados no la pierden: se muestra en gris)
		const bool bArmored = Enemy->bOnlyDefeatedByHoles;
		const float HealthPct = A->GetMaxHealth() > 0.f ? A->GetHealth() / A->GetMaxHealth() : 0.f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X - 1.f, Y - 1.f, Width + 2.f, 8.f);
		DrawRect(bArmored ? FLinearColor(0.45f, 0.45f, 0.5f) : FLinearColor(0.75f, 0.12f, 0.15f), X, Y, Width * HealthPct, 6.f);

		// Postura: se vacía con los golpes; rota = parpadea en dorado (momento de empujar)
		const float PoisePct = A->MaxPoise > 0.f ? A->GetPoise() / A->MaxPoise : 0.f;
		const bool bBroken = A->IsPoiseBroken();
		const bool bBlinkOn = FMath::Fmod(GetWorld()->GetTimeSeconds(), 0.4f) < 0.2f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X - 1.f, Y + 8.f, Width + 2.f, 5.f);
		DrawRect(bBroken ? (bBlinkOn ? FLinearColor(1.f, 0.8f, 0.2f) : FLinearColor(0.6f, 0.4f, 0.1f)) : FLinearColor(0.9f, 0.8f, 0.55f),
			X, Y + 9.f, Width * (bBroken ? 1.f : PoisePct), 3.f);

		if (!Enemy->EnemyName.IsEmpty() && GEngine)
		{
			float TextW = 0.f;
			float TextH = 0.f;
			const FString Label = Enemy->EnemyName.ToString();
			UFont* Font = GEngine->GetSmallFont();
			GetTextSize(Label, TextW, TextH, Font);
			DrawText(Label, FLinearColor(0.95f, 0.92f, 0.85f), Screen.X - TextW * 0.5f, Y - TextH - 3.f, Font);
		}
	}
}

void ADreamHUD::DrawLockOnMarker()
{
	const ADreamPlayerCharacter* Player = GetDreamPlayer();
	const ADreamCharacterBase* Target = Player ? Player->GetLockOnTarget() : nullptr;
	if (!Target || !PlayerOwner)
	{
		return;
	}

	FVector2D Screen;
	if (PlayerOwner->ProjectWorldLocationToScreen(Target->GetActorLocation(), Screen))
	{
		const float Size = 10.f;
		DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.9f), Screen.X - Size * 0.5f, Screen.Y - Size * 0.5f, Size, Size);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.9f), Screen.X - 2.f, Screen.Y - 2.f, 4.f, 4.f);
	}
}

#undef LOCTEXT_NAMESPACE
