#include "Combat/DreamAttributeComponent.h"

UDreamAttributeComponent::UDreamAttributeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UDreamAttributeComponent::BeginPlay()
{
	Super::BeginPlay();
	RestoreAll();
}

int32 UDreamAttributeComponent::GetLevelUpCost(int32 CurrentLevel)
{
	// Curva típica del género: barata al principio y cada vez más cara.
	const float L = static_cast<float>(FMath::Max(CurrentLevel, 1));
	const float Curve = 0.02f * L * L * L + 3.06f * L * L + 105.6f * L - 895.f;
	return FMath::Max(FMath::RoundToInt(Curve), 400 + 40 * CurrentLevel);
}

bool UDreamAttributeComponent::CanRaiseStat(EDreamStat Stat) const
{
	return Stat != EDreamStat::MAX && Stats.Get(Stat) < DreamStats::MaxStatValue;
}

bool UDreamAttributeComponent::RaiseStat(EDreamStat Stat)
{
	if (!CanRaiseStat(Stat))
	{
		return false;
	}

	if (int32* Value = Stats.GetMutable(Stat))
	{
		++(*Value);
		++Level;
		OnLevelChanged.Broadcast(Level, Stat);
		BroadcastAll();
		return true;
	}
	return false;
}

float UDreamAttributeComponent::ComputeMaxHealth(const FDreamStatBlock& InStats) const
{
	return (300.f + DreamStats::SoftCapped(InStats.Vitality, 40, 30.f, 8.f)) * MaxHealthScale * FMath::Max(1.f + BonusMaxHealthPct, 0.1f);
}

float UDreamAttributeComponent::ComputeMaxStamina(const FDreamStatBlock& InStats) const
{
	return (70.f + DreamStats::SoftCapped(InStats.Endurance, 40, 2.5f, 0.6f)) * FMath::Max(1.f + BonusMaxStaminaPct, 0.1f);
}

float UDreamAttributeComponent::ComputeMaxLucidity(const FDreamStatBlock& InStats) const
{
	return (30.f + DreamStats::SoftCapped(InStats.Lucidity, 40, 4.f, 1.f)) * FMath::Max(1.f + BonusMaxLucidityPct, 0.1f);
}

float UDreamAttributeComponent::GetMaxHealth() const
{
	return ComputeMaxHealth(Stats);
}

float UDreamAttributeComponent::GetMaxStamina() const
{
	return ComputeMaxStamina(Stats);
}

float UDreamAttributeComponent::GetMaxLucidity() const
{
	return ComputeMaxLucidity(Stats);
}

int32 UDreamAttributeComponent::GetCostForLevels(int32 FromLevel, int32 Count)
{
	int32 Total = 0;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Total += GetLevelUpCost(FromLevel + Index);
	}
	return Total;
}

int32 UDreamAttributeComponent::CountAllocatedPoints(const FDreamStatBlock& NewStats) const
{
	int32 Points = 0;
	for (int32 Index = 0; Index < static_cast<int32>(EDreamStat::MAX); ++Index)
	{
		const EDreamStat Stat = static_cast<EDreamStat>(Index);
		const int32 Diff = NewStats.Get(Stat) - Stats.Get(Stat);
		if (Diff < 0 || NewStats.Get(Stat) > DreamStats::MaxStatValue)
		{
			return -1;
		}
		Points += Diff;
	}
	return Points;
}

bool UDreamAttributeComponent::ApplyStatAllocation(const FDreamStatBlock& NewStats)
{
	const int32 Points = CountAllocatedPoints(NewStats);
	if (Points <= 0)
	{
		return false;
	}
	Stats = NewStats;
	Level += Points;
	OnLevelChanged.Broadcast(Level, EDreamStat::MAX);
	BroadcastAll();
	return true;
}

float UDreamAttributeComponent::ApplyDamage(float Amount, AActor* DamageInstigator)
{
	if (bDead || bInvulnerable || Amount <= 0.f)
	{
		return 0.f;
	}

	const float Floor = bCannotDieFromDamage ? 1.f : 0.f;
	const float Actual = FMath::Min(Amount * DamageTakenMultiplier, FMath::Max(Health - Floor, 0.f));
	if (Actual <= 0.f)
	{
		return 0.f;
	}

	Health -= Actual;
	OnHealthChanged.Broadcast(Health, GetMaxHealth());

	if (Health <= 0.f)
	{
		Die(DamageInstigator, EDreamDeathCause::Damage);
	}
	return Actual;
}

void UDreamAttributeComponent::Heal(float Amount)
{
	if (bDead || Amount <= 0.f)
	{
		return;
	}
	Health = FMath::Min(Health + Amount, GetMaxHealth());
	OnHealthChanged.Broadcast(Health, GetMaxHealth());
}

void UDreamAttributeComponent::Kill(AActor* Killer, EDreamDeathCause Cause)
{
	if (bDead)
	{
		return;
	}
	Health = 0.f;
	OnHealthChanged.Broadcast(Health, GetMaxHealth());
	Die(Killer, Cause);
}

void UDreamAttributeComponent::Die(AActor* Killer, EDreamDeathCause Cause)
{
	bDead = true;
	OnDeath.Broadcast(Killer, Cause);
}

void UDreamAttributeComponent::RestoreAll()
{
	bDead = false;
	bPoiseBroken = false;
	PoiseBrokenTimeLeft = 0.f;
	Health = GetMaxHealth();
	Stamina = GetMaxStamina();
	LucidityPoints = GetMaxLucidity();
	Poise = MaxPoise;
	BroadcastAll();
}

bool UDreamAttributeComponent::ConsumeStamina(float Amount)
{
	if (bDead || Stamina <= 0.f)
	{
		return false;
	}
	Stamina = FMath::Max(Stamina - Amount, 0.f);
	TimeSinceStaminaUse = 0.f;
	OnStaminaChanged.Broadcast(Stamina, GetMaxStamina());
	return true;
}

bool UDreamAttributeComponent::ConsumeLucidity(float Amount)
{
	if (bDead || LucidityPoints < Amount)
	{
		return false;
	}
	LucidityPoints -= Amount;
	OnLucidityChanged.Broadcast(LucidityPoints, GetMaxLucidity());
	return true;
}

void UDreamAttributeComponent::RestoreLucidity(float Amount)
{
	if (bDead || Amount <= 0.f)
	{
		return;
	}
	LucidityPoints = FMath::Min(LucidityPoints + Amount, GetMaxLucidity());
	OnLucidityChanged.Broadcast(LucidityPoints, GetMaxLucidity());
}

void UDreamAttributeComponent::RefreshMaxValues()
{
	Health = FMath::Min(Health, GetMaxHealth());
	Stamina = FMath::Min(Stamina, GetMaxStamina());
	LucidityPoints = FMath::Min(LucidityPoints, GetMaxLucidity());
	if (!bPoiseBroken)
	{
		Poise = FMath::Min(Poise, MaxPoise);
	}
	BroadcastAll();
}

bool UDreamAttributeComponent::ApplyPoiseDamage(float Amount)
{
	if (bDead)
	{
		return false;
	}
	if (bPoiseBroken)
	{
		return true;
	}

	Poise = FMath::Max(Poise - Amount, 0.f);
	TimeSincePoiseDamage = 0.f;
	OnPoiseChanged.Broadcast(Poise, MaxPoise);

	if (Poise <= 0.f)
	{
		bPoiseBroken = true;
		PoiseBrokenTimeLeft = PoiseBrokenDuration;
		OnPoiseBroken.Broadcast();
		return true;
	}
	return false;
}

void UDreamAttributeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bDead)
	{
		return;
	}

	// Estamina
	TimeSinceStaminaUse += DeltaTime;
	const float MaxSt = GetMaxStamina();
	if (TimeSinceStaminaUse >= StaminaRegenDelay && Stamina < MaxSt)
	{
		Stamina = FMath::Min(Stamina + StaminaRegenPerSecond * DeltaTime, MaxSt);
		OnStaminaChanged.Broadcast(Stamina, MaxSt);
	}

	// Lucidez (solo si hay regeneración: por defecto, se recupera al descansar)
	const float MaxLuc = GetMaxLucidity();
	if (LucidityRegenPerSecond > 0.f && LucidityPoints < MaxLuc)
	{
		LucidityPoints = FMath::Min(LucidityPoints + LucidityRegenPerSecond * DeltaTime, MaxLuc);
		OnLucidityChanged.Broadcast(LucidityPoints, MaxLuc);
	}

	// Postura
	if (bPoiseBroken)
	{
		PoiseBrokenTimeLeft -= DeltaTime;
		if (PoiseBrokenTimeLeft <= 0.f)
		{
			bPoiseBroken = false;
			Poise = MaxPoise;
			OnPoiseChanged.Broadcast(Poise, MaxPoise);
		}
	}
	else
	{
		TimeSincePoiseDamage += DeltaTime;
		if (TimeSincePoiseDamage >= PoiseRegenDelay && Poise < MaxPoise)
		{
			Poise = FMath::Min(Poise + PoiseRegenPerSecond * DeltaTime, MaxPoise);
			OnPoiseChanged.Broadcast(Poise, MaxPoise);
		}
	}
}

void UDreamAttributeComponent::BroadcastAll()
{
	OnHealthChanged.Broadcast(Health, GetMaxHealth());
	OnStaminaChanged.Broadcast(Stamina, GetMaxStamina());
	OnLucidityChanged.Broadcast(LucidityPoints, GetMaxLucidity());
	OnPoiseChanged.Broadcast(Poise, MaxPoise);
}
