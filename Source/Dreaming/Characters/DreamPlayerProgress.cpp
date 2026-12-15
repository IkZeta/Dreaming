// ADreamPlayerCharacter: viaje entre lucecitas y partida guardada.
// Separado de DreamPlayerCharacter.cpp para no mezclarlo con el combate.

#include "Characters/DreamPlayerCharacter.h"

#include "Animation/DreamAnimInstance.h"
#include "Camera/PlayerCameraManager.h"
#include "Combat/DreamAttributeComponent.h"
#include "Combat/DreamPajamaData.h"
#include "Combat/DreamWeaponData.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Save/DreamSaveGame.h"
#include "Save/DreamSaveSubsystem.h"
#include "TimerManager.h"
#include "UObject/UObjectIterator.h"
#include "World/DreamNightLight.h"
#include "World/DreamRealityPickup.h"

namespace DreamProgress
{
	const TCHAR* TransientPrefix = TEXT("transient:");

	/** Las armas y pijamas creados por código no tienen ruta de asset: se guardan por nombre. */
	FString MakeObjectId(const UObject* Object)
	{
		if (!Object)
		{
			return FString();
		}
		return Object->IsAsset() ? Object->GetPathName() : FString(TransientPrefix) + Object->GetName();
	}

	template <typename T>
	T* ResolveObjectId(const FString& Id, const UWorld* World)
	{
		if (Id.IsEmpty())
		{
			return nullptr;
		}
		if (Id.StartsWith(TransientPrefix))
		{
			const FString Name = Id.RightChop(FCString::Strlen(TransientPrefix));
			for (TObjectIterator<T> It; It; ++It)
			{
				if (It->GetName() == Name && It->GetWorld() == World)
				{
					return *It;
				}
			}
			return nullptr;
		}
		return Cast<T>(FSoftObjectPath(Id).TryLoad());
	}
}

// --- Viaje entre lucecitas ---------------------------------------------------------

bool ADreamPlayerCharacter::TravelToNightLight(ADreamNightLight* Target)
{
	ADreamNightLight* Current = LastNightLight.Get();
	if (!bIsAtNightLight || bIsTravelling || IsDead() || !Target || !Target->bLit || Target == Current)
	{
		return false;
	}

	bIsTravelling = true;
	const float HalfFade = TravelFadeSeconds * 0.5f;
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (PC && PC->PlayerCameraManager && HalfFade > 0.f)
	{
		PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, HalfFade, FLinearColor::Black, false, true);
	}

	const TWeakObjectPtr<ADreamNightLight> WeakTarget(Target);
	GetWorldTimerManager().SetTimer(TravelTimer,
		FTimerDelegate::CreateUObject(this, &ADreamPlayerCharacter::FinishTravel, WeakTarget),
		FMath::Max(HalfFade, 0.01f), false);
	return true;
}

void ADreamPlayerCharacter::FinishTravel(TWeakObjectPtr<ADreamNightLight> Target)
{
	bIsTravelling = false;
	APlayerController* PC = Cast<APlayerController>(GetController());
	const float HalfFade = TravelFadeSeconds * 0.5f;
	ADreamNightLight* NewLight = Target.Get();

	if (NewLight && !IsDead() && bIsAtNightLight)
	{
		if (ADreamNightLight* OldLight = LastNightLight.Get())
		{
			OldLight->SetCatPresent(false);
		}

		// Aparece en el punto de reaparición de la otra lucecita, sentado mirándola.
		const FVector Location = NewLight->GetRespawnTransform().GetLocation();
		FVector ToLight = NewLight->GetActorLocation() - Location;
		ToLight.Z = 0.f;
		const FRotator Facing = ToLight.IsNearlyZero() ? NewLight->GetRespawnTransform().Rotator() : ToLight.Rotation();

		GetCharacterMovement()->StopMovementImmediately();
		SetActorLocationAndRotation(Location, FRotator(0.f, Facing.Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		if (Controller)
		{
			Controller->SetControlRotation(FRotator(-15.f, Facing.Yaw, 0.f));
		}
		LastSafeLocation = Location;
		SafeLocationCandidate = Location;

		LastNightLight = NewLight;
		PlayDreamAnim(EDreamAnim::SitIdle, -1.f, true, false, false, 0.f);
		RestAtNightLight();
	}

	if (PC && PC->PlayerCameraManager && HalfFade > 0.f)
	{
		PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, HalfFade, FLinearColor::Black, false, false);
	}
}

// --- Partida guardada ----------------------------------------------------------------

void ADreamPlayerCharacter::NotifySaveSystemReady()
{
	if (UDreamSaveSubsystem* Saves = UDreamSaveSubsystem::Get(this))
	{
		Saves->NotifyPlayerReady(this);
	}
}

void ADreamPlayerCharacter::ExportProgress(UDreamSaveGame* Save) const
{
	if (!Save)
	{
		return;
	}

	Save->Stats = Attributes->Stats;
	Save->Level = Attributes->Level;
	Save->Reality = FragmentedReality;
	Save->bHasEyeDrops = bHasEyeDrops;
	Save->MaxEyeDropCharges = MaxEyeDropCharges;

	Save->WeaponIds.Reset();
	for (const UDreamWeaponData* Weapon : WeaponSlots)
	{
		Save->WeaponIds.Add(DreamProgress::MakeObjectId(Weapon));
	}
	Save->EquippedWeaponIndex = WeaponSlots.IndexOfByKey(GetEquippedWeapon());
	Save->PajamaId = DreamProgress::MakeObjectId(EquippedPajama);

	if (const ADreamNightLight* Light = RespawnNightLight.Get())
	{
		Save->RespawnNightLight = Light->GetLightId();
	}

	if (const ADreamRealityPickup* Stain = DroppedReality.Get())
	{
		Save->bHasDroppedReality = true;
		Save->DroppedRealityMap = UDreamSaveSubsystem::GetCleanMapName(GetWorld());
		Save->DroppedRealityLocation = Stain->GetActorLocation();
		Save->DroppedRealityAmount = Stain->Amount;
	}
	else
	{
		Save->bHasDroppedReality = false;
		Save->DroppedRealityAmount = 0;
	}
}

void ADreamPlayerCharacter::ImportProgress(const UDreamSaveGame* Save)
{
	if (!Save)
	{
		return;
	}

	Attributes->Stats = Save->Stats;
	Attributes->Level = FMath::Max(1, Save->Level);
	Attributes->RestoreAll();

	FragmentedReality = FMath::Max(0, Save->Reality);
	OnRealityChanged.Broadcast(FragmentedReality);

	bHasEyeDrops = Save->bHasEyeDrops;
	MaxEyeDropCharges = FMath::Max(0, Save->MaxEyeDropCharges);
	EyeDropCharges = bHasEyeDrops ? MaxEyeDropCharges : 0;

	// Equipo: solo se sustituye si se encuentra algo (si no, se queda con lo que traiga el nivel).
	const UWorld* World = GetWorld();
	TArray<TObjectPtr<UDreamWeaponData>> Weapons;
	for (const FString& Id : Save->WeaponIds)
	{
		if (UDreamWeaponData* Weapon = DreamProgress::ResolveObjectId<UDreamWeaponData>(Id, World))
		{
			Weapons.Add(Weapon);
		}
	}
	if (Weapons.Num() > 0)
	{
		WeaponSlots = Weapons;
		const FString EquippedId = Save->WeaponIds.IsValidIndex(Save->EquippedWeaponIndex) ? Save->WeaponIds[Save->EquippedWeaponIndex] : FString();
		UDreamWeaponData* ToEquip = DreamProgress::ResolveObjectId<UDreamWeaponData>(EquippedId, World);
		EquipWeapon(ToEquip ? ToEquip : WeaponSlots[0].Get());
	}
	if (UDreamPajamaData* Pajama = DreamProgress::ResolveObjectId<UDreamPajamaData>(Save->PajamaId, World))
	{
		EquipPajama(Pajama);
	}
}

void ADreamPlayerCharacter::PlaceAtNightLight(ADreamNightLight* NightLight)
{
	if (!NightLight)
	{
		return;
	}
	RespawnNightLight = NightLight;
	LastNightLight = NightLight;
	RespawnTransform = NightLight->GetRespawnTransform();

	GetCharacterMovement()->StopMovementImmediately();
	SetActorLocationAndRotation(RespawnTransform.GetLocation(), RespawnTransform.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	if (Controller)
	{
		Controller->SetControlRotation(RespawnTransform.Rotator());
	}
	LastSafeLocation = GetActorLocation();
	SafeLocationCandidate = LastSafeLocation;
}

void ADreamPlayerCharacter::RestoreDroppedReality(const FVector& Location, int32 Amount)
{
	if (Amount <= 0 || !RealityPickupClass)
	{
		return;
	}
	if (ADreamRealityPickup* OldPickup = DroppedReality.Get())
	{
		OldPickup->Destroy();
	}
	DroppedReality.Reset();

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ADreamRealityPickup* Pickup = GetWorld()->SpawnActor<ADreamRealityPickup>(RealityPickupClass, Location, FRotator::ZeroRotator, SpawnParams))
	{
		Pickup->Amount = Amount;
		DroppedReality = Pickup;
	}
}
