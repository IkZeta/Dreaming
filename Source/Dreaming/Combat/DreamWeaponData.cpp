#include "Combat/DreamWeaponData.h"

bool UDreamWeaponData::MeetsRequirements(const FDreamStatBlock& Stats) const
{
	for (const TPair<EDreamStat, int32>& Req : Requirements)
	{
		if (Stats.Get(Req.Key) < Req.Value)
		{
			return false;
		}
	}
	return true;
}

float UDreamWeaponData::CalculateDamage(const FDreamStatBlock& Stats, bool bHeavy) const
{
	return CalculateHit(Stats, bHeavy, FDreamWeaponState()).GetTotalDamage();
}

EDreamScalingGrade UDreamWeaponData::GetInfusedScalingGrade(EDreamStat Stat, EDreamInfusion Infusion) const
{
	if (Stat == EDreamStat::MAX)
	{
		return EDreamScalingGrade::None;
	}
	const FDreamInfusionRules& Rules = DreamBuild::GetInfusionRules(bCanBeInfused ? Infusion : EDreamInfusion::Standard);
	return DreamBuild::ShiftGrade(GetScalingGrade(Stat), Rules.GradeShift[static_cast<int32>(Stat)]);
}

FDreamOutgoingHit UDreamWeaponData::CalculateHit(const FDreamStatBlock& Stats, bool bHeavy, const FDreamWeaponState& State) const
{
	const EDreamInfusion Infusion = bCanBeInfused ? State.Infusion : EDreamInfusion::Standard;
	const FDreamInfusionRules& Rules = DreamBuild::GetInfusionRules(Infusion);
	const float HeavyMult = bHeavy ? HeavyDamageMultiplier : 1.f;
	const float Base = BaseDamage * Rules.BaseDamageMult * DreamBuild::UpgradeBaseMultiplier(State.UpgradeLevel);

	float Total = 0.f;
	if (!MeetsRequirements(Stats))
	{
		// Sin requisitos: pega la mitad y no escala, como manda el género.
		Total = Base * 0.5f * HeavyMult;
	}
	else
	{
		float Bonus = 0.f;
		for (int32 Index = 0; Index < static_cast<int32>(EDreamStat::MAX); ++Index)
		{
			const EDreamStat Stat = static_cast<EDreamStat>(Index);
			const EDreamScalingGrade Grade = GetInfusedScalingGrade(Stat, Infusion);
			Bonus += DreamStats::GradeMultiplier(Grade) * DreamStats::StatCurve(Stats.Get(Stat));
		}
		Total = Base * (1.f + Bonus * DreamBuild::UpgradeScalingMultiplier(State.UpgradeLevel)) * HeavyMult;
	}

	const float MagicFraction = FMath::Clamp(FMath::Max(GetBaseMagicFraction(), Rules.MinMagicFraction), 0.f, 1.f);

	FDreamOutgoingHit Hit;
	Hit.MagicDamage = Total * MagicFraction;
	Hit.EnergyDamage = Total - Hit.MagicDamage;
	Hit.PoiseDamage = GetPoiseDamage(bHeavy) * Rules.PoiseMult;
	Hit.Knockback = GetKnockback(bHeavy) * Rules.KnockbackMult;
	Hit.LucidityOnHit = Rules.LucidityOnHit;
	return Hit;
}

EDreamScalingGrade UDreamWeaponData::GetScalingGrade(EDreamStat Stat) const
{
	const EDreamScalingGrade* Grade = Scaling.Find(Stat);
	return Grade ? *Grade : EDreamScalingGrade::None;
}

FPrimaryAssetId UDreamWeaponData::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("DreamWeapon"), GetFName());
}
