#include "Combat/DreamBuildComponent.h"

#include "Characters/DreamPlayerCharacter.h"
#include "Combat/DreamAttributeComponent.h"
#include "Combat/DreamPajamaData.h"
#include "Combat/DreamStickerData.h"
#include "Combat/DreamWeaponData.h"

namespace
{
	/** Puntos por encima de 10 (el valor inicial de todos los stats). */
	float AboveBase(int32 Value, int32 SoftCap, float PerPointBefore, float PerPointAfter)
	{
		return DreamStats::SoftCapped(FMath::Max(Value - 10, 0), SoftCap - 10, PerPointBefore, PerPointAfter);
	}

	/** Cómo cambia la voltereta con la carga: distancia, duración, invulnerabilidad y estamina. */
	struct FDodgeScale { float Distance; float Time; float Invulnerability; float Stamina; };

	FDodgeScale GetDodgeScale(EDreamEquipLoad Load)
	{
		switch (Load)
		{
		case EDreamEquipLoad::Medium:		return { 0.92f, 1.06f, 0.90f, 1.10f };
		case EDreamEquipLoad::Heavy:		return { 0.75f, 1.20f, 0.75f, 1.25f };
		case EDreamEquipLoad::Overloaded:	return { 0.40f, 1.40f, 0.40f, 1.50f };
		default:							return { 1.f, 1.f, 1.f, 1.f };
		}
	}
}

UDreamBuildComponent::UDreamBuildComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UDreamBuildComponent::BeginPlay()
{
	Super::BeginPlay();

	if (ADreamPlayerCharacter* Player = GetPlayer())
	{
		Player->Attributes->OnLevelChanged.AddDynamic(this, &UDreamBuildComponent::HandleLevelChanged);
	}
	if (EquippedStickers.Num() < StickerSlots)
	{
		EquippedStickers.SetNum(StickerSlots);
	}
	RefreshDerivedStats();
}

ADreamPlayerCharacter* UDreamBuildComponent::GetPlayer() const
{
	return Cast<ADreamPlayerCharacter>(GetOwner());
}

void UDreamBuildComponent::HandleLevelChanged(int32 NewLevel, EDreamStat RaisedStat)
{
	RefreshDerivedStats();
}

// --- Armas ----------------------------------------------------------------------

FDreamWeaponState UDreamBuildComponent::GetWeaponState(const UDreamWeaponData* Weapon) const
{
	if (const FDreamWeaponState* State = WeaponStates.Find(const_cast<UDreamWeaponData*>(Weapon)))
	{
		return *State;
	}
	return FDreamWeaponState();
}

void UDreamBuildComponent::SetWeaponState(UDreamWeaponData* Weapon, const FDreamWeaponState& NewState)
{
	if (!Weapon)
	{
		return;
	}
	FDreamWeaponState Clamped = NewState;
	Clamped.UpgradeLevel = FMath::Clamp(Clamped.UpgradeLevel, 0, DreamBuild::MaxUpgradeLevel);
	WeaponStates.Add(Weapon, Clamped);
	RefreshDerivedStats();
}

int32 UDreamBuildComponent::GetNextUpgradeCost(const UDreamWeaponData* Weapon) const
{
	return Weapon ? DreamBuild::GetUpgradeCost(GetWeaponState(Weapon).UpgradeLevel) : 0;
}

bool UDreamBuildComponent::CanEditWeaponsNow() const
{
	const ADreamPlayerCharacter* Player = GetPlayer();
	return Player && !Player->IsDead() && (!bUpgradesNeedNightLight || Player->IsAtNightLight());
}

bool UDreamBuildComponent::TryUpgradeWeapon(UDreamWeaponData* Weapon)
{
	ADreamPlayerCharacter* Player = GetPlayer();
	if (!Weapon || !Player || !CanEditWeaponsNow())
	{
		return false;
	}
	FDreamWeaponState State = GetWeaponState(Weapon);
	if (State.UpgradeLevel >= DreamBuild::MaxUpgradeLevel)
	{
		return false;
	}
	if (!Player->SpendReality(DreamBuild::GetUpgradeCost(State.UpgradeLevel)))
	{
		return false;
	}
	++State.UpgradeLevel;
	SetWeaponState(Weapon, State);
	return true;
}

bool UDreamBuildComponent::IsInfusionUnlocked(EDreamInfusion Infusion) const
{
	return Infusion == EDreamInfusion::Standard || UnlockedInfusions.Contains(Infusion);
}

void UDreamBuildComponent::UnlockInfusion(EDreamInfusion Infusion)
{
	if (Infusion != EDreamInfusion::Standard && Infusion != EDreamInfusion::MAX)
	{
		UnlockedInfusions.AddUnique(Infusion);
		OnBuildChanged.Broadcast();
	}
}

bool UDreamBuildComponent::TryInfuseWeapon(UDreamWeaponData* Weapon, EDreamInfusion Infusion)
{
	ADreamPlayerCharacter* Player = GetPlayer();
	if (!Weapon || !Player || !Weapon->bCanBeInfused || Infusion == EDreamInfusion::MAX
		|| !IsInfusionUnlocked(Infusion) || !CanEditWeaponsNow())
	{
		return false;
	}
	FDreamWeaponState State = GetWeaponState(Weapon);
	if (State.Infusion == Infusion)
	{
		return false;
	}
	if (!Player->SpendReality(DreamBuild::GetInfusionCost(Infusion)))
	{
		return false;
	}
	State.Infusion = Infusion;
	SetWeaponState(Weapon, State);
	return true;
}

bool UDreamBuildComponent::StoreWeapon(UDreamWeaponData* Weapon)
{
	ADreamPlayerCharacter* Player = GetPlayer();
	if (!Weapon || !Player || Player->IsBusy() || !Player->WeaponSlots.Contains(Weapon))
	{
		return false;
	}
	Player->WeaponSlots.Remove(Weapon);
	StoredWeapons.AddUnique(Weapon);
	if (Player->GetEquippedWeapon() == Weapon)
	{
		Player->EquipWeapon(Player->WeaponSlots.Num() > 0 ? Player->WeaponSlots[0].Get() : nullptr);
	}
	RefreshDerivedStats();
	return true;
}

bool UDreamBuildComponent::TakeStoredWeapon(UDreamWeaponData* Weapon)
{
	ADreamPlayerCharacter* Player = GetPlayer();
	if (!Weapon || !Player || Player->IsBusy() || !StoredWeapons.Contains(Weapon))
	{
		return false;
	}
	StoredWeapons.Remove(Weapon);
	Player->WeaponSlots.AddUnique(Weapon);
	if (!Player->GetEquippedWeapon())
	{
		Player->EquipWeapon(Weapon);
	}
	RefreshDerivedStats();
	return true;
}

// --- Pegatinas -----------------------------------------------------------------

void UDreamBuildComponent::AddSticker(UDreamStickerData* Sticker)
{
	if (Sticker && !OwnedStickers.Contains(Sticker))
	{
		OwnedStickers.Add(Sticker);
		OnBuildChanged.Broadcast();
	}
}

bool UDreamBuildComponent::EquipSticker(UDreamStickerData* Sticker, int32 Slot)
{
	if (!Sticker || Slot < 0 || Slot >= StickerSlots)
	{
		return false;
	}
	AddSticker(Sticker);
	if (EquippedStickers.Num() < StickerSlots)
	{
		EquippedStickers.SetNum(StickerSlots);
	}
	// La misma pegatina no puede estar en dos huecos.
	for (TObjectPtr<UDreamStickerData>& Equipped : EquippedStickers)
	{
		if (Equipped.Get() == Sticker)
		{
			Equipped = nullptr;
		}
	}
	EquippedStickers[Slot] = Sticker;
	RefreshDerivedStats();
	return true;
}

void UDreamBuildComponent::UnequipSticker(int32 Slot)
{
	if (EquippedStickers.IsValidIndex(Slot) && EquippedStickers[Slot])
	{
		EquippedStickers[Slot] = nullptr;
		RefreshDerivedStats();
	}
}

bool UDreamBuildComponent::IsStickerEquipped(const UDreamStickerData* Sticker) const
{
	if (!Sticker)
	{
		return false;
	}
	for (int32 Slot = 0; Slot < FMath::Min(StickerSlots, EquippedStickers.Num()); ++Slot)
	{
		if (EquippedStickers[Slot].Get() == Sticker)
		{
			return true;
		}
	}
	return false;
}

void UDreamBuildComponent::AddStickerSlot()
{
	if (StickerSlots < MaxStickerSlots)
	{
		++StickerSlots;
		EquippedStickers.SetNum(FMath::Max(EquippedStickers.Num(), StickerSlots));
		OnBuildChanged.Broadcast();
	}
}

// --- Efectos -------------------------------------------------------------------

float UDreamBuildComponent::GetEquipmentModifier(EDreamModifier Type) const
{
	float Total = 0.f;
	if (const ADreamPlayerCharacter* Player = GetPlayer())
	{
		if (const UDreamPajamaData* Pajama = Player->GetEquippedPajama())
		{
			for (const FDreamModifier& Mod : Pajama->Modifiers)
			{
				if (Mod.Type == Type) { Total += Mod.Value; }
			}
		}
	}
	for (int32 Slot = 0; Slot < FMath::Min(StickerSlots, EquippedStickers.Num()); ++Slot)
	{
		if (const UDreamStickerData* Sticker = EquippedStickers[Slot])
		{
			for (const FDreamModifier& Mod : Sticker->Modifiers)
			{
				if (Mod.Type == Type) { Total += Mod.Value; }
			}
		}
	}
	return Total;
}

float UDreamBuildComponent::GetStatModifier(EDreamModifier Type, const FDreamStatBlock& Stats)
{
	// Cada stat, además de lo suyo, da un pequeño efecto secundario que empuja hacia un estilo de juego.
	switch (Type)
	{
	case EDreamModifier::EnergyAbsorption:		return AboveBase(Stats.Vitality, 40, 0.002f, 0.001f);		// 40: 6 %,  99: ~9 %
	case EDreamModifier::KnockbackResistance:	return AboveBase(Stats.Endurance, 40, 0.003f, 0.001f);		// 40: 0.09, 99: ~0.15
	case EDreamModifier::KnockbackPct:			return AboveBase(Stats.Strength, 40, 0.005f, 0.002f);		// 40: 15 %, 99: ~27 %
	case EDreamModifier::AttackSpeedPct:		return AboveBase(Stats.Dexterity, 40, 0.004f, 0.001f);		// 40: 12 %, 99: ~18 %
	case EDreamModifier::MagicAbsorption:		return AboveBase(Stats.Imagination, 40, 0.003f, 0.001f);	// 40: 9 %,  99: ~15 %
	case EDreamModifier::LucidityRegen:			return AboveBase(Stats.Lucidity, 40, 0.05f, 0.02f);		// 40: 1.5/s, 99: ~2.7/s
	default:									return 0.f;
	}
}

float UDreamBuildComponent::GetModifierTotalWithStats(EDreamModifier Type, const FDreamStatBlock& Stats) const
{
	return GetEquipmentModifier(Type) + GetStatModifier(Type, Stats);
}

float UDreamBuildComponent::GetModifierTotal(EDreamModifier Type) const
{
	const ADreamPlayerCharacter* Player = GetPlayer();
	return Player ? GetModifierTotalWithStats(Type, Player->Attributes->Stats) : GetEquipmentModifier(Type);
}

// --- Golpes ---------------------------------------------------------------------

FDreamOutgoingHit UDreamBuildComponent::ComputeWeaponHit(const UDreamWeaponData* Weapon, bool bHeavy, const FDreamStatBlock& Stats) const
{
	FDreamOutgoingHit Hit;
	if (Weapon)
	{
		Hit = Weapon->CalculateHit(Stats, bHeavy, GetWeaponState(Weapon));
	}
	else
	{
		const ADreamPlayerCharacter* Player = GetPlayer();
		Hit.EnergyDamage = (Player ? Player->UnarmedDamage : 40.f) * (bHeavy ? 1.5f : 1.f);
		Hit.Knockback = 300.f;
		Hit.PoiseDamage = 8.f;
	}

	const float AllDamage = GetModifierTotalWithStats(EDreamModifier::AllDamagePct, Stats);
	Hit.EnergyDamage *= FMath::Max(1.f + AllDamage + GetModifierTotalWithStats(EDreamModifier::EnergyDamagePct, Stats), 0.f);
	Hit.MagicDamage *= FMath::Max(1.f + AllDamage + GetModifierTotalWithStats(EDreamModifier::MagicDamagePct, Stats), 0.f);
	Hit.Knockback *= FMath::Max(1.f + GetModifierTotalWithStats(EDreamModifier::KnockbackPct, Stats), 0.f);
	Hit.PoiseDamage *= FMath::Max(1.f + GetModifierTotalWithStats(EDreamModifier::PoiseDamagePct, Stats), 0.f);
	Hit.LucidityOnHit += GetModifierTotalWithStats(EDreamModifier::LucidityOnHit, Stats);
	return Hit;
}

FDreamOutgoingHit UDreamBuildComponent::ComputeSpecialHit(const UDreamWeaponData* Weapon, const FDreamStatBlock& Stats) const
{
	FDreamOutgoingHit Hit = ComputeWeaponHit(Weapon, true, Stats);
	if (!Weapon)
	{
		return Hit;
	}
	// El especial usa su propio empuje y postura, con la cera y las pegatinas aplicadas igual.
	const FDreamInfusionRules& Rules = DreamBuild::GetInfusionRules(Weapon->bCanBeInfused ? GetWeaponState(Weapon).Infusion : EDreamInfusion::Standard);
	const float DamageMult = Weapon->SpecialDamageMultiplier * FMath::Max(1.f + GetModifierTotalWithStats(EDreamModifier::SpecialDamagePct, Stats), 0.f);
	Hit.EnergyDamage *= DamageMult;
	Hit.MagicDamage *= DamageMult;
	Hit.Knockback = Weapon->SpecialKnockback * Rules.KnockbackMult * FMath::Max(1.f + GetModifierTotalWithStats(EDreamModifier::KnockbackPct, Stats), 0.f);
	Hit.PoiseDamage = Weapon->SpecialPoiseDamage * Rules.PoiseMult * FMath::Max(1.f + GetModifierTotalWithStats(EDreamModifier::PoiseDamagePct, Stats), 0.f);
	return Hit;
}

float UDreamBuildComponent::GetAttackSpeed(const UDreamWeaponData* Weapon) const
{
	float Bonus = GetModifierTotal(EDreamModifier::AttackSpeedPct);
	if (Weapon && Weapon->bCanBeInfused)
	{
		Bonus += DreamBuild::GetInfusionRules(GetWeaponState(Weapon).Infusion).AttackSpeedBonus;
	}
	return FMath::Clamp(1.f + Bonus, 0.5f, 1.6f);
}

float UDreamBuildComponent::GetStaminaCostMultiplier() const
{
	return FMath::Max(1.f + GetModifierTotal(EDreamModifier::StaminaCostPct), 0.3f);
}

float UDreamBuildComponent::GetLucidityCostMultiplier() const
{
	return FMath::Max(1.f + GetModifierTotal(EDreamModifier::LucidityCostPct), 0.3f);
}

int32 UDreamBuildComponent::GetSpecialChargeHits(const UDreamWeaponData* Weapon) const
{
	if (!Weapon)
	{
		return 0;
	}
	const int32 Reduction = FMath::RoundToInt(GetModifierTotal(EDreamModifier::SpecialChargeHits));
	return FMath::Max(Weapon->SpecialChargeHits - Reduction, 1);
}

float UDreamBuildComponent::GetBlockReduction(const UDreamWeaponData* Weapon) const
{
	const float Base = Weapon ? Weapon->BlockDamageReduction : 0.5f;
	return FMath::Clamp(Base + GetModifierTotal(EDreamModifier::BlockReduction), 0.f, 0.95f);
}

// --- Carga -------------------------------------------------------------------------

float UDreamBuildComponent::GetEquipLoad() const
{
	float Load = 0.f;
	if (const ADreamPlayerCharacter* Player = GetPlayer())
	{
		TSet<const UDreamWeaponData*> Counted;
		for (const UDreamWeaponData* Weapon : Player->WeaponSlots)
		{
			if (Weapon && !Counted.Contains(Weapon))
			{
				Counted.Add(Weapon);
				Load += Weapon->Weight;
			}
		}
		// El arma en la mano también pesa aunque no esté en la lista.
		const UDreamWeaponData* Equipped = Player->GetEquippedWeapon();
		if (Equipped && !Counted.Contains(Equipped))
		{
			Load += Equipped->Weight;
		}
		if (const UDreamPajamaData* Pajama = Player->GetEquippedPajama())
		{
			Load += Pajama->Weight;
		}
	}
	return Load;
}

float UDreamBuildComponent::GetMaxEquipLoadWithStats(const FDreamStatBlock& Stats) const
{
	// Aguante 10: 40. Aguante 40: 70. Aguante 99: ~100.
	return 30.f + DreamStats::SoftCapped(Stats.Endurance, 40, 1.f, 0.5f) + GetEquipmentModifier(EDreamModifier::EquipLoad);
}

float UDreamBuildComponent::GetMaxEquipLoad() const
{
	const ADreamPlayerCharacter* Player = GetPlayer();
	return Player ? GetMaxEquipLoadWithStats(Player->Attributes->Stats) : 40.f;
}

EDreamEquipLoad UDreamBuildComponent::GetLoadClass() const
{
	return DreamBuild::GetLoadClass(GetEquipLoad(), GetMaxEquipLoad());
}

// --- Aplicar ---------------------------------------------------------------------------

void UDreamBuildComponent::CaptureBaseValues()
{
	const ADreamPlayerCharacter* Player = GetPlayer();
	if (bCapturedBase || !Player)
	{
		return;
	}
	bCapturedBase = true;
	BaseMaxPoise = Player->Attributes->MaxPoise;
	BaseKnockbackResistance = Player->KnockbackResistance;
	BaseStaminaRegen = Player->Attributes->StaminaRegenPerSecond;
	BaseDodgeDistance = Player->DodgeDistance;
	BaseBackstepDistance = Player->BackstepDistance;
	BaseDodgeMoveTime = Player->DodgeMoveTime;
	BaseDodgeDuration = Player->DodgeDuration;
	BaseDodgeInvulnerability = Player->DodgeInvulnerability;
	BaseDodgeStaminaCost = Player->DodgeStaminaCost;
	BaseEyeDropHeal = Player->EyeDropHealFraction;
	BaseRiposteMultiplier = Player->RiposteDamageMultiplier;
}

void UDreamBuildComponent::RefreshDerivedStats()
{
	ADreamPlayerCharacter* Player = GetPlayer();
	if (!Player || !Player->Attributes)
	{
		return;
	}
	CaptureBaseValues();
	UDreamAttributeComponent* A = Player->Attributes;
	const UDreamPajamaData* Pajama = Player->GetEquippedPajama();

	// Defensa: el pijama para un porcentaje de todo, y además hay absorción por tipo.
	const float PajamaReduction = Pajama ? FMath::Clamp(Pajama->DamageReduction, 0.f, 0.9f) : 0.f;
	A->DamageTakenMultiplier = FMath::Max((1.f - PajamaReduction) * (1.f + GetModifierTotal(EDreamModifier::DamageTakenPct)), 0.05f);
	A->EnergyAbsorption = FMath::Clamp(GetModifierTotal(EDreamModifier::EnergyAbsorption), -1.f, 0.9f);
	A->MagicAbsorption = FMath::Clamp(GetModifierTotal(EDreamModifier::MagicAbsorption), -1.f, 0.9f);

	// Máximos y regeneración.
	A->BonusMaxHealthPct = GetModifierTotal(EDreamModifier::MaxHealthPct);
	A->BonusMaxStaminaPct = GetModifierTotal(EDreamModifier::MaxStaminaPct);
	A->BonusMaxLucidityPct = GetModifierTotal(EDreamModifier::MaxLucidityPct);
	A->StaminaRegenPerSecond = BaseStaminaRegen * FMath::Max(1.f + GetModifierTotal(EDreamModifier::StaminaRegenPct), 0.1f);
	A->LucidityRegenPerSecond = FMath::Max(GetModifierTotal(EDreamModifier::LucidityRegen), 0.f);

	// Postura y empuje: claves cerca de los agujeros.
	A->MaxPoise = BaseMaxPoise + (Pajama ? Pajama->PoiseBonus : 0.f) + GetModifierTotal(EDreamModifier::MaxPoise);
	Player->KnockbackResistance = FMath::Clamp(BaseKnockbackResistance + (Pajama ? Pajama->KnockbackResistanceBonus : 0.f)
		+ GetModifierTotal(EDreamModifier::KnockbackResistance), 0.f, 1.f);

	// Voltereta según la carga.
	const FDodgeScale Dodge = GetDodgeScale(GetLoadClass());
	Player->DodgeDistance = BaseDodgeDistance * Dodge.Distance;
	Player->BackstepDistance = BaseBackstepDistance * FMath::Max(Dodge.Distance, 0.6f);
	Player->DodgeMoveTime = BaseDodgeMoveTime * Dodge.Time;
	Player->DodgeDuration = FMath::Max(BaseDodgeDuration * Dodge.Time, Player->DodgeMoveTime);
	Player->DodgeInvulnerability = FMath::Max(BaseDodgeInvulnerability * Dodge.Invulnerability + GetModifierTotal(EDreamModifier::DodgeInvulnerability), 0.f);
	Player->DodgeStaminaCost = BaseDodgeStaminaCost * Dodge.Stamina;

	// Gotas y contraataque.
	Player->EyeDropHealFraction = FMath::Clamp(BaseEyeDropHeal * (1.f + GetModifierTotal(EDreamModifier::EyeDropHealPct)), 0.f, 1.f);
	Player->RiposteDamageMultiplier = FMath::Max(BaseRiposteMultiplier + GetModifierTotal(EDreamModifier::RiposteDamage), 1.f);

	A->RefreshMaxValues();
	OnBuildChanged.Broadcast();
}
