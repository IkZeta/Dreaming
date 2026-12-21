#include "AI/DreamFoox.h"

#include "Combat/DreamAttributeComponent.h"
#include "Core/DreamAssets.h"
#include "GameFramework/CharacterMovementComponent.h"

#define LOCTEXT_NAMESPACE "DreamFoox"

ADreamFoox::ADreamFoox()
{
	EnemyName = LOCTEXT("Foox", "Foox");
	ModelAsset = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(DreamAssets::Foox));
	FallbackModelAsset = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(DreamAssets::FooxBlender));
	ModelCapsuleRadius = 40.f;
	ModelCapsuleHalfHeight = 52.f;
	PlaceholderColor = FLinearColor(0.9f, 0.5f, 0.15f);

	RealityReward = 60;
	Attributes->MaxHealthScale = 0.5f; // tres golpes de bate
	Attributes->MaxPoise = 20.f;
	Attributes->PoiseBrokenDuration = 1.1f;
	bFlinchOnHit = true;

	GetCharacterMovement()->MaxWalkSpeed = 380.f;
	AggroRange = 750.f;
	AttackCooldown = 1.5f;
	StandoffDistance = 150.f;
	TurnRate = 540.f;
	MaxSimultaneousAttackers = 2;
	ReactiveDodgeChance = 0.35f;
	bRetreatAfterAttack = true;

	FDreamEnemyMove Bite;
	Bite.Name = TEXT("Bite");
	Bite.Anim = EDreamAnim::AttackLight;
	Bite.Windup = 0.38f;
	Bite.ActiveTime = 0.12f;
	Bite.Recovery = 0.55f;
	Bite.MaxRange = 70.f;
	Bite.Reach = 80.f;
	Bite.ArcDegrees = 100.f;
	Bite.Damage = 25.f;
	Bite.PoiseDamage = 8.f;
	Bite.Knockback = 200.f;
	Bite.Advance = 40.f;
	Bite.Weight = 3.f;
	Bite.ComboNext = TEXT("BiteFollowUp");
	Bite.ComboChance = 0.35f;
	Moves.Add(Bite);

	FDreamEnemyMove FollowUp = Bite;
	FollowUp.Name = TEXT("BiteFollowUp");
	FollowUp.Windup = 0.28f; // el segundo llega antes: castiga a quien se confía tras el primero
	FollowUp.Damage = 20.f;
	FollowUp.bComboOnly = true;
	FollowUp.ComboNext = NAME_None;
	FollowUp.ComboChance = 0.f;
	Moves.Add(FollowUp);

	FDreamEnemyMove Pounce;
	Pounce.Name = TEXT("Pounce");
	Pounce.Kind = EDreamMoveKind::Charge;
	Pounce.Anim = EDreamAnim::AttackHeavy;
	Pounce.Windup = 0.55f;
	Pounce.ActiveTime = 0.35f;
	Pounce.Recovery = 0.8f;
	Pounce.MinRange = 140.f;
	Pounce.MaxRange = 360.f;
	Pounce.Reach = 40.f;
	Pounce.ArcDegrees = 140.f;
	Pounce.Damage = 38.f;
	Pounce.PoiseDamage = 15.f;
	Pounce.Knockback = 380.f;
	Pounce.Advance = 340.f;
	Pounce.TrackingRate = 260.f;
	Pounce.Weight = 1.5f;
	Pounce.Cooldown = 3.f;
	Moves.Add(Pounce);

	FDreamEnemyMove Dodge;
	Dodge.Name = TEXT("Dodge");
	Dodge.Kind = EDreamMoveKind::Dodge;
	Dodge.Anim = EDreamAnim::Backstep; // si el modelo no la tiene, salta sin animación
	Dodge.Windup = 0.f;
	Dodge.ActiveTime = 0.22f;
	Dodge.Recovery = 0.12f;
	Dodge.Advance = 220.f;
	Dodge.Cooldown = 2.f;
	Moves.Add(Dodge);
}

#undef LOCTEXT_NAMESPACE
