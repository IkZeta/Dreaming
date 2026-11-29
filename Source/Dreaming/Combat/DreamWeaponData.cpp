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
	const float HeavyMult = bHeavy ? HeavyDamageMultiplier : 1.f;

	// Sin requisitos: pega la mitad y no escala, como manda el género.
	if (!MeetsRequirements(Stats))
	{
		return BaseDamage * 0.5f * HeavyMult;
	}

	float Bonus = 0.f;
	for (const TPair<EDreamStat, EDreamScalingGrade>& Scale : Scaling)
	{
		Bonus += DreamStats::GradeMultiplier(Scale.Value) * DreamStats::StatCurve(Stats.Get(Scale.Key));
	}
	return BaseDamage * (1.f + Bonus) * HeavyMult;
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
