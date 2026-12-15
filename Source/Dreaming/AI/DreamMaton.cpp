#include "AI/DreamMaton.h"

#include "Combat/DreamAttributeComponent.h"
#include "Core/DreamAssets.h"
#include "GameFramework/CharacterMovementComponent.h"

#define LOCTEXT_NAMESPACE "DreamMaton"

ADreamMaton::ADreamMaton()
{
	EnemyName = LOCTEXT("Bully", "Bully");
	ModelAsset = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(DreamAssets::Maton));
	ModelCapsuleRadius = 70.f;
	ModelCapsuleHalfHeight = 120.f;
	PlaceholderColor = FLinearColor(0.5f, 0.15f, 0.15f);

	RealityReward = 400;
	Attributes->MaxHealthScale = 3.5f;
	Attributes->MaxPoise = 80.f;
	Attributes->PoiseBrokenDuration = 3.5f;
	KnockbackResistance = 0.6f;
	PoiseBrokenKnockbackMultiplier = 1.7f;
	HitStopHeavy = 0.12f;

	GetCharacterMovement()->MaxWalkSpeed = 300.f;
	AggroRange = 1600.f;
	AttackCooldown = 1.9f;
	StandoffDistance = 220.f;
	TurnRate = 240.f;
	MaxSimultaneousAttackers = 1;
	bSeeksPushAngles = true;
	HoleBehindPlayerDistance = 600.f;
	ReactiveDodgeChance = 0.12f; // de vez en cuando se aparta de un golpe

	FDreamEnemyMove Jab;
	Jab.Name = TEXT("Jab");
	Jab.Anim = EDreamAnim::AttackLight;
	Jab.Windup = 0.5f;
	Jab.ActiveTime = 0.12f;
	Jab.Recovery = 0.8f;
	Jab.MaxRange = 100.f;
	Jab.Reach = 120.f;
	Jab.ArcDegrees = 90.f;
	Jab.Damage = 55.f;
	Jab.PoiseDamage = 20.f;
	Jab.Knockback = 450.f;
	Jab.Advance = 60.f;
	Jab.TrackingRate = 160.f;
	Jab.Weight = 2.f;
	Jab.ComboNext = TEXT("Haymaker");
	Jab.ComboChance = 0.4f;
	Moves.Add(Jab);

	FDreamEnemyMove Haymaker;
	Haymaker.Name = TEXT("Haymaker");
	Haymaker.Anim = EDreamAnim::AttackHeavy;
	Haymaker.Windup = 0.85f;
	Haymaker.ActiveTime = 0.15f;
	Haymaker.Recovery = 1.2f;
	Haymaker.MaxRange = 110.f;
	Haymaker.Reach = 140.f;
	Haymaker.ArcDegrees = 160.f;
	Haymaker.Damage = 95.f;
	Haymaker.PoiseDamage = 45.f;
	Haymaker.Knockback = 900.f;
	Haymaker.Advance = 80.f;
	Haymaker.TrackingRate = 110.f;
	Haymaker.bHyperArmor = true;
	Haymaker.Weight = 1.f;
	Haymaker.HoleBehindPlayerWeight = 2.f;
	Moves.Add(Haymaker);

	FDreamEnemyMove Shove;
	Shove.Name = TEXT("Shove");
	Shove.Anim = EDreamAnim::CastLight;
	Shove.Windup = 0.6f;
	Shove.ActiveTime = 0.15f;
	Shove.Recovery = 0.9f;
	Shove.MaxRange = 110.f;
	Shove.Reach = 130.f;
	Shove.ArcDegrees = 100.f;
	Shove.Damage = 20.f;
	Shove.PoiseDamage = 30.f;
	Shove.Knockback = 1500.f; // lo que tira a Kroker a los agujeros
	Shove.Advance = 50.f;
	Shove.TrackingRate = 140.f;
	Shove.Weight = 0.4f;
	Shove.HoleBehindPlayerWeight = 8.f;
	Shove.Cooldown = 2.5f;
	Moves.Add(Shove);

	FDreamEnemyMove Pound;
	Pound.Name = TEXT("GroundPound");
	Pound.Anim = EDreamAnim::CastHeavy;
	Pound.Windup = 1.f;
	Pound.ActiveTime = 0.12f;
	Pound.Recovery = 1.3f;
	Pound.MaxRange = 160.f;
	Pound.Reach = 220.f;
	Pound.ArcDegrees = 360.f;
	Pound.Damage = 70.f;
	Pound.PoiseDamage = 40.f;
	Pound.Knockback = 700.f;
	Pound.bHyperArmor = true;
	Pound.ExposeTime = 1.5f; // se le quedan los puños clavados: momento de pegarle
	Pound.Weight = 0.8f;
	Pound.Cooldown = 6.f;
	Moves.Add(Pound);

	FDreamEnemyMove Charge;
	Charge.Name = TEXT("ShoulderCharge");
	Charge.Kind = EDreamMoveKind::Charge;
	Charge.Anim = EDreamAnim::Run;
	Charge.Windup = 0.75f;
	Charge.ActiveTime = 0.6f;
	Charge.Recovery = 1.f;
	Charge.MinRange = 260.f;
	Charge.MaxRange = 700.f;
	Charge.Reach = 40.f;
	Charge.ArcDegrees = 120.f;
	Charge.Damage = 60.f;
	Charge.PoiseDamage = 35.f;
	Charge.Knockback = 1100.f;
	Charge.Advance = 650.f;
	Charge.TrackingRate = 90.f;
	Charge.bHyperArmor = true;
	Charge.Weight = 1.f;
	Charge.HoleBehindPlayerWeight = 2.5f;
	Charge.Cooldown = 5.f;
	Moves.Add(Charge);

	FDreamEnemyMove Backstep;
	Backstep.Name = TEXT("Backstep");
	Backstep.Kind = EDreamMoveKind::Dodge;
	Backstep.Anim = EDreamAnim::Backstep;
	Backstep.Windup = 0.f;
	Backstep.ActiveTime = 0.3f;
	Backstep.Recovery = 0.25f;
	Backstep.Advance = 200.f;
	Backstep.Cooldown = 5.f;
	Moves.Add(Backstep);
}

#undef LOCTEXT_NAMESPACE
