#include "Combat/DreamBuildTypes.h"

#include "Characters/DreamCharacterBase.h"
#include "Combat/DreamAttributeComponent.h"

#define LOCTEXT_NAMESPACE "DreamBuild"

float FDreamOutgoingHit::ResolveDamageAgainst(const ADreamCharacterBase* Target) const
{
	if (!Target || !Target->Attributes)
	{
		return GetTotalDamage();
	}
	const UDreamAttributeComponent* A = Target->Attributes;
	const float Energy = EnergyDamage * (1.f - FMath::Clamp(A->EnergyAbsorption, -1.f, 0.95f));
	const float Magic = MagicDamage * (1.f - FMath::Clamp(A->MagicAbsorption, -1.f, 0.95f));
	return FMath::Max(Energy + Magic, 0.f);
}

namespace
{
	FDreamInfusionRules MakeRules(float Base, float MinMagic, int32 Vit, int32 End, int32 Str, int32 Dex, int32 Ima, int32 Luc,
		float Knock, float Poise, float Speed, float LucOnHit)
	{
		FDreamInfusionRules R;
		R.BaseDamageMult = Base;
		R.MinMagicFraction = MinMagic;
		R.GradeShift[static_cast<int32>(EDreamStat::Vitality)] = Vit;
		R.GradeShift[static_cast<int32>(EDreamStat::Endurance)] = End;
		R.GradeShift[static_cast<int32>(EDreamStat::Strength)] = Str;
		R.GradeShift[static_cast<int32>(EDreamStat::Dexterity)] = Dex;
		R.GradeShift[static_cast<int32>(EDreamStat::Imagination)] = Ima;
		R.GradeShift[static_cast<int32>(EDreamStat::Lucidity)] = Luc;
		R.KnockbackMult = Knock;
		R.PoiseMult = Poise;
		R.AttackSpeedBonus = Speed;
		R.LucidityOnHit = LucOnHit;
		return R;
	}
}

const FDreamInfusionRules& DreamBuild::GetInfusionRules(EDreamInfusion Infusion)
{
	//                                                 base  magia  Vit End Str Dex Ima Luc  empuje postura veloc. luc/golpe
	static const FDreamInfusionRules Standard = MakeRules(1.00f, -1.f, 0, 0, 0, 0, 0, 0, 1.00f, 1.00f, 0.00f, 0.f);
	static const FDreamInfusionRules Heavy    = MakeRules(1.05f, -1.f, 0, 0, 2, -9, -9, -9, 1.15f, 1.10f, 0.00f, 0.f);
	static const FDreamInfusionRules Quick    = MakeRules(0.95f, -1.f, 0, 0, -9, 2, -9, -9, 0.90f, 0.90f, 0.08f, 0.f);
	static const FDreamInfusionRules Dreamy   = MakeRules(0.90f, 0.5f, 0, 0, -1, -1, 3, 0, 1.00f, 1.00f, 0.00f, 0.f);
	static const FDreamInfusionRules Lucid    = MakeRules(0.90f, -1.f, 0, 0, -1, -1, -1, 3, 1.00f, 1.00f, 0.00f, 3.f);
	static const FDreamInfusionRules Pushy    = MakeRules(0.80f, -1.f, 0, 0, 1, -1, -1, 0, 1.50f, 1.30f, 0.00f, 0.f);

	switch (Infusion)
	{
	case EDreamInfusion::Heavy:		return Heavy;
	case EDreamInfusion::Quick:		return Quick;
	case EDreamInfusion::Dreamy:	return Dreamy;
	case EDreamInfusion::Lucid:		return Lucid;
	case EDreamInfusion::Pushy:		return Pushy;
	default:						return Standard;
	}
}

EDreamScalingGrade DreamBuild::ShiftGrade(EDreamScalingGrade Grade, int32 Steps)
{
	if (Steps == 0)
	{
		return Grade;
	}
	// Bajar no crea escalado donde no lo había.
	if (Grade == EDreamScalingGrade::None && Steps < 0)
	{
		return EDreamScalingGrade::None;
	}
	const int32 Value = FMath::Clamp(static_cast<int32>(Grade) + Steps,
		static_cast<int32>(EDreamScalingGrade::None), static_cast<int32>(EDreamScalingGrade::S));
	return static_cast<EDreamScalingGrade>(Value);
}

int32 DreamBuild::GetUpgradeCost(int32 CurrentLevel)
{
	if (CurrentLevel < 0 || CurrentLevel >= MaxUpgradeLevel)
	{
		return 0;
	}
	// +0 -> +1: 300, +5 -> +6: ~4400, +9 -> +10: ~9500. Todo el camino: unos 43 000.
	const float Next = static_cast<float>(CurrentLevel + 1);
	return FMath::RoundToInt(300.f * FMath::Pow(Next, 1.5f) / 50.f) * 50;
}

int32 DreamBuild::GetInfusionCost(EDreamInfusion Infusion)
{
	return Infusion == EDreamInfusion::Standard ? 0 : 1500;
}

EDreamEquipLoad DreamBuild::GetLoadClass(float Load, float MaxLoad)
{
	const float Ratio = MaxLoad > 0.f ? Load / MaxLoad : 2.f;
	if (Ratio <= 0.3f) { return EDreamEquipLoad::Light; }
	if (Ratio <= 0.7f) { return EDreamEquipLoad::Medium; }
	if (Ratio <= 1.0f) { return EDreamEquipLoad::Heavy; }
	return EDreamEquipLoad::Overloaded;
}

FText DreamBuild::GetInfusionDisplayName(EDreamInfusion Infusion)
{
	switch (Infusion)
	{
	case EDreamInfusion::Heavy:		return LOCTEXT("InfHeavy", "Red crayon");
	case EDreamInfusion::Quick:		return LOCTEXT("InfQuick", "Yellow crayon");
	case EDreamInfusion::Dreamy:	return LOCTEXT("InfDreamy", "Purple crayon");
	case EDreamInfusion::Lucid:		return LOCTEXT("InfLucid", "Blue crayon");
	case EDreamInfusion::Pushy:		return LOCTEXT("InfPushy", "Green crayon");
	default:						return LOCTEXT("InfStandard", "No crayon");
	}
}

FText DreamBuild::GetInfusionDescription(EDreamInfusion Infusion)
{
	switch (Infusion)
	{
	case EDreamInfusion::Heavy:		return LOCTEXT("InfHeavyDesc", "Scales only with Strength. Pushes a bit harder.");
	case EDreamInfusion::Quick:		return LOCTEXT("InfQuickDesc", "Scales only with Dexterity. Attacks a bit faster.");
	case EDreamInfusion::Dreamy:	return LOCTEXT("InfDreamyDesc", "Half of the damage becomes magic and scales with Imagination.");
	case EDreamInfusion::Lucid:		return LOCTEXT("InfLucidDesc", "Scales with Lucidity. Every hit restores some lucidity.");
	case EDreamInfusion::Pushy:		return LOCTEXT("InfPushyDesc", "Less damage, but much more knockback and poise damage. Made for dream holes.");
	default:						return LOCTEXT("InfStandardDesc", "The weapon as it came out of the toy box.");
	}
}

FText DreamBuild::GetModifierDisplayName(EDreamModifier Modifier)
{
	switch (Modifier)
	{
	case EDreamModifier::EnergyDamagePct:		return LOCTEXT("ModEnergyDamage", "energy damage");
	case EDreamModifier::MagicDamagePct:		return LOCTEXT("ModMagicDamage", "magic damage");
	case EDreamModifier::AllDamagePct:			return LOCTEXT("ModAllDamage", "damage dealt");
	case EDreamModifier::DamageTakenPct:		return LOCTEXT("ModDamageTaken", "damage taken");
	case EDreamModifier::EnergyAbsorption:		return LOCTEXT("ModEnergyAbs", "energy absorption");
	case EDreamModifier::MagicAbsorption:		return LOCTEXT("ModMagicAbs", "magic absorption");
	case EDreamModifier::KnockbackPct:			return LOCTEXT("ModKnockback", "knockback");
	case EDreamModifier::KnockbackResistance:	return LOCTEXT("ModKnockRes", "knockback resistance");
	case EDreamModifier::PoiseDamagePct:		return LOCTEXT("ModPoiseDamage", "poise damage");
	case EDreamModifier::MaxPoise:				return LOCTEXT("ModMaxPoise", "poise");
	case EDreamModifier::MaxHealthPct:			return LOCTEXT("ModMaxHealth", "max health");
	case EDreamModifier::MaxStaminaPct:			return LOCTEXT("ModMaxStamina", "max stamina");
	case EDreamModifier::MaxLucidityPct:		return LOCTEXT("ModMaxLucidity", "max lucidity");
	case EDreamModifier::StaminaRegenPct:		return LOCTEXT("ModStaminaRegen", "stamina recovery");
	case EDreamModifier::LucidityRegen:			return LOCTEXT("ModLucidityRegen", "lucidity per second");
	case EDreamModifier::LucidityOnHit:			return LOCTEXT("ModLucidityOnHit", "lucidity per hit");
	case EDreamModifier::EquipLoad:				return LOCTEXT("ModEquipLoad", "equip load");
	case EDreamModifier::DodgeInvulnerability:	return LOCTEXT("ModDodgeInv", "s of roll invulnerability");
	case EDreamModifier::RiposteDamage:			return LOCTEXT("ModRiposte", "riposte multiplier");
	case EDreamModifier::SpecialChargeHits:		return LOCTEXT("ModSpecialHits", "hits to charge the special");
	case EDreamModifier::SpecialDamagePct:		return LOCTEXT("ModSpecialDamage", "special damage");
	case EDreamModifier::EyeDropHealPct:		return LOCTEXT("ModEyeDrops", "eye drops healing");
	case EDreamModifier::BlockReduction:		return LOCTEXT("ModBlock", "damage blocked");
	case EDreamModifier::AttackSpeedPct:		return LOCTEXT("ModAttackSpeed", "attack speed");
	case EDreamModifier::StaminaCostPct:		return LOCTEXT("ModStaminaCost", "stamina cost");
	case EDreamModifier::LucidityCostPct:		return LOCTEXT("ModLucidityCost", "lucidity cost");
	default:									return FText::GetEmpty();
	}
}

bool DreamBuild::IsPercentModifier(EDreamModifier Modifier)
{
	switch (Modifier)
	{
	case EDreamModifier::EnergyDamagePct:
	case EDreamModifier::MagicDamagePct:
	case EDreamModifier::AllDamagePct:
	case EDreamModifier::DamageTakenPct:
	case EDreamModifier::EnergyAbsorption:
	case EDreamModifier::MagicAbsorption:
	case EDreamModifier::KnockbackPct:
	case EDreamModifier::KnockbackResistance:
	case EDreamModifier::PoiseDamagePct:
	case EDreamModifier::MaxHealthPct:
	case EDreamModifier::MaxStaminaPct:
	case EDreamModifier::MaxLucidityPct:
	case EDreamModifier::StaminaRegenPct:
	case EDreamModifier::SpecialDamagePct:
	case EDreamModifier::EyeDropHealPct:
	case EDreamModifier::BlockReduction:
	case EDreamModifier::AttackSpeedPct:
	case EDreamModifier::StaminaCostPct:
	case EDreamModifier::LucidityCostPct:
		return true;
	default:
		return false;
	}
}

FText DreamBuild::FormatModifier(const FDreamModifier& Modifier)
{
	const FText Name = GetModifierDisplayName(Modifier.Type);
	FNumberFormattingOptions Options;
	Options.AlwaysSign = true;
	if (IsPercentModifier(Modifier.Type))
	{
		Options.MaximumFractionalDigits = 0;
		return FText::Format(LOCTEXT("ModPercentFmt", "{0} % {1}"), FText::AsNumber(Modifier.Value * 100.f, &Options), Name);
	}
	Options.MaximumFractionalDigits = 2;
	return FText::Format(LOCTEXT("ModFlatFmt", "{0} {1}"), FText::AsNumber(Modifier.Value, &Options), Name);
}

FText DreamBuild::GetEquipLoadDisplayName(EDreamEquipLoad LoadClass)
{
	switch (LoadClass)
	{
	case EDreamEquipLoad::Light:		return LOCTEXT("LoadLight", "Light");
	case EDreamEquipLoad::Medium:		return LOCTEXT("LoadMedium", "Medium");
	case EDreamEquipLoad::Heavy:		return LOCTEXT("LoadHeavy", "Heavy");
	default:							return LOCTEXT("LoadOver", "Overloaded");
	}
}

FText DreamBuild::GetGradeLetter(EDreamScalingGrade Grade)
{
	switch (Grade)
	{
	case EDreamScalingGrade::E: return FText::FromString(TEXT("E"));
	case EDreamScalingGrade::D: return FText::FromString(TEXT("D"));
	case EDreamScalingGrade::C: return FText::FromString(TEXT("C"));
	case EDreamScalingGrade::B: return FText::FromString(TEXT("B"));
	case EDreamScalingGrade::A: return FText::FromString(TEXT("A"));
	case EDreamScalingGrade::S: return FText::FromString(TEXT("S"));
	default:                    return FText::FromString(TEXT("-"));
	}
}

#undef LOCTEXT_NAMESPACE
