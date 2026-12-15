#include "AI/DreamBedBoss.h"

#include "Characters/DreamPlayerCharacter.h"
#include "Combat/DreamAttributeComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/DreamAssets.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "World/DreamHole.h"

#define LOCTEXT_NAMESPACE "DreamBedBoss"

ADreamBedBoss::ADreamBedBoss()
{
	EnemyName = LOCTEXT("BedBoss", "The Bed");
	ModelAsset = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(DreamAssets::BedBoss));
	ModelCapsuleRadius = 120.f;
	ModelCapsuleHalfHeight = 100.f;
	PlaceholderColor = FLinearColor(0.85f, 0.55f, 0.75f);

	RealityReward = 5000;
	bRespawnsOnReset = false;
	Attributes->MaxHealthScale = 8.f;
	Attributes->MaxPoise = 160.f;
	Attributes->PoiseBrokenDuration = 3.f;
	Attributes->PoiseRegenDelay = 3.f;
	KnockbackResistance = 0.9f;
	PoiseBrokenKnockbackMultiplier = 0.8f; // con la postura rota se la puede arrimar a un agujero
	PoiseBreakStunDuration = 2.f;
	HitStopHeavy = 0.13f;

	GetCharacterMovement()->MaxWalkSpeed = 260.f;
	AggroRange = 1800.f;
	AggroReactionTime = 0.8f;
	AttackCooldown = 1.4f;
	StandoffDistance = 320.f;
	TurnRate = 150.f;
	bIgnoreAttackSlots = true;
	bSeeksPushAngles = true;
	HoleBehindPlayerDistance = 700.f;

	PhaseHealthThresholds = { 0.6f, 0.3f };
	PhaseTransitionTime = 1.6f;
	PhaseWindupScale = { 1.f, 0.9f, 0.8f };
	ExposedDamageMultiplier = 1.6f;
	ExposedPoiseMultiplier = 2.f;

	FDreamEnemyMove Swipe;
	Swipe.Name = TEXT("ClawSwipe");
	Swipe.Anim = EDreamAnim::AttackLight;
	Swipe.Windup = 0.6f;
	Swipe.ActiveTime = 0.15f;
	Swipe.Recovery = 0.8f;
	Swipe.MaxRange = 220.f;
	Swipe.Reach = 260.f;
	Swipe.ArcDegrees = 150.f;
	Swipe.Damage = 60.f;
	Swipe.PoiseDamage = 25.f;
	Swipe.Knockback = 600.f;
	Swipe.Advance = 60.f;
	Swipe.TrackingRate = 150.f;
	Swipe.Weight = 3.f;
	Swipe.HoleBehindPlayerWeight = 1.5f;
	Swipe.ComboNext = TEXT("ClawSwipe2");
	Swipe.ComboChance = 0.45f;
	Moves.Add(Swipe);

	FDreamEnemyMove Swipe2 = Swipe;
	Swipe2.Name = TEXT("ClawSwipe2");
	Swipe2.Windup = 0.45f; // la otra pinza, más rápida
	Swipe2.bComboOnly = true;
	Swipe2.ComboNext = TEXT("PillowSlam");
	Swipe2.ComboChance = 0.3f;
	Moves.Add(Swipe2);

	FDreamEnemyMove Slam;
	Slam.Name = TEXT("PillowSlam");
	Slam.Anim = EDreamAnim::AttackHeavy;
	Slam.Windup = 1.1f;
	Slam.ActiveTime = 0.15f;
	Slam.Recovery = 1.4f;
	Slam.MaxRange = 260.f;
	Slam.Reach = 300.f;
	Slam.ArcDegrees = 360.f;
	Slam.Damage = 90.f;
	Slam.PoiseDamage = 50.f;
	Slam.Knockback = 900.f;
	Slam.TrackingRate = 60.f;
	Slam.bHyperArmor = true;
	Slam.ExposeTime = 2.2f; // la almohada queda a ras de suelo: los ojos a tiro
	Slam.Weight = 1.5f;
	Slam.Cooldown = 5.f;
	Moves.Add(Slam);

	FDreamEnemyMove Grab;
	Grab.Name = TEXT("Grab");
	Grab.Kind = EDreamMoveKind::Grab;
	Grab.Anim = EDreamAnim::Grab;
	Grab.Windup = 0.9f;
	Grab.ActiveTime = 0.2f;
	Grab.Recovery = 1.7f; // incluye tenerlo en la pinza (GrabHoldTime) y lanzarlo
	Grab.MinRange = 60.f;
	Grab.MaxRange = 300.f;
	Grab.Reach = 320.f;
	Grab.ArcDegrees = 70.f;
	Grab.Damage = 20.f; // el apretón; el daño gordo es al lanzarlo
	Grab.PoiseDamage = 0.f;
	Grab.Knockback = 0.f;
	Grab.bUnblockable = true;
	Grab.TrackingRate = 120.f;
	Grab.Weight = 1.f;
	Grab.Cooldown = 7.f;
	Moves.Add(Grab);

	FDreamEnemyMove Charge;
	Charge.Name = TEXT("Charge");
	Charge.Kind = EDreamMoveKind::Charge;
	Charge.Anim = EDreamAnim::None; // corre con la locomoción
	Charge.Windup = 1.f;
	Charge.ActiveTime = 1.3f;
	Charge.Recovery = 1.2f;
	Charge.MinRange = 450.f;
	Charge.MaxRange = 2200.f;
	Charge.Reach = 60.f;
	Charge.ArcDegrees = 160.f;
	Charge.Damage = 80.f;
	Charge.PoiseDamage = 40.f;
	Charge.Knockback = 1200.f;
	Charge.Advance = 1700.f;
	Charge.bIgnoreHoles = true; // embiste a lo bruto: puede caerse en un agujero
	Charge.bHyperArmor = true;
	Charge.TrackingRate = 150.f;
	Charge.Weight = 1.5f;
	Charge.Cooldown = 6.f;
	Charge.MaxPhase = 1;
	Moves.Add(Charge);

	FDreamEnemyMove Frenzy = Charge;
	Frenzy.Name = TEXT("ChargeFrenzy");
	Frenzy.MinPhase = 2;
	Frenzy.MaxPhase = 99;
	Frenzy.Windup = 0.8f;
	Frenzy.Recovery = 0.8f;
	Frenzy.MaxRange = 3000.f;
	Frenzy.ComboNext = TEXT("ChargeFrenzy");
	Frenzy.ComboChance = 0.5f;
	Moves.Add(Frenzy);

	FDreamEnemyMove Quake;
	Quake.Name = TEXT("DreamQuake");
	Quake.Kind = EDreamMoveKind::Custom;
	Quake.Anim = EDreamAnim::AttackHeavy;
	Quake.Windup = 1.2f;
	Quake.ActiveTime = 0.2f;
	Quake.Recovery = 1.2f;
	Quake.MaxRange = 1500.f;
	Quake.Reach = 320.f;
	Quake.ArcDegrees = 360.f;
	Quake.Damage = 30.f;
	Quake.PoiseDamage = 30.f;
	Quake.Knockback = 700.f;
	Quake.bHyperArmor = true;
	Quake.MinPhase = 1;
	Quake.Weight = 1.2f;
	Quake.Cooldown = 12.f;
	Moves.Add(Quake);
}

ADreamBedBoss* ADreamBedBoss::GetActiveBoss(const UObject* WorldContextObject)
{
	UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	for (TActorIterator<ADreamBedBoss> It(World); It; ++It)
	{
		if (It->IsInCombat())
		{
			return *It;
		}
	}
	return nullptr;
}

void ADreamBedBoss::BeginPlay()
{
	Super::BeginPlay();

	// Sin agujeros asignados: los que empiezan cerrados dentro de su zona (o cerca de su sitio).
	if (ArenaHoles.Num() == 0)
	{
		const FVector Home = GetActorLocation();
		for (TActorIterator<ADreamHole> It(GetWorld()); It; ++It)
		{
			if (It->bStartsOpen || It->CycleOpenSeconds > 0.f)
			{
				continue;
			}
			const FVector HoleLocation = It->GetActorLocation();
			const bool bInside = !LeashExtent.IsNearlyZero()
				? (FMath::Abs(HoleLocation.X - LeashCenter.X) <= LeashExtent.X && FMath::Abs(HoleLocation.Y - LeashCenter.Y) <= LeashExtent.Y)
				: FVector::Dist2D(HoleLocation, Home) <= 2500.f;
			if (bInside && FMath::Abs(HoleLocation.Z - Home.Z) < 600.f)
			{
				ArenaHoles.Add(*It);
			}
		}
	}
	UpdateEyeGlow();
}

void ADreamBedBoss::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bFightStarted && IsInCombat())
	{
		bFightStarted = true;
		OnBossFightStarted();
	}

	UpdateGrab(DeltaSeconds);
	UpdateEyeGlow();
}

// --- Agarre -----------------------------------------------------------------------------

bool ADreamBedBoss::TryGrab(const FDreamEnemyMove& Move, ADreamPlayerCharacter* Player)
{
	if (!Player || GrabbedPlayer.IsValid())
	{
		return false;
	}
	GrabbedPlayer = Player;
	GrabTime = 0.f;
	GrabStandZ = Player->GetActorLocation().Z;

	Player->StopBlocking();
	Player->ReleaseLockOn();
	if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
	{
		Player->DisableInput(PC);
	}
	Player->GetCharacterMovement()->StopMovementImmediately();
	Player->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	Player->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);

	// El apretón.
	const FVector Direction = (Player->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	Player->ReceiveDreamHit(Move.Damage, 0.f, Direction, 0.f, this);
	Player->ApplyHitStop(HitStopLight);

	OnPlayerGrabbed();
	return true;
}

FVector ADreamBedBoss::GetGrabHoldLocation() const
{
	const USkeletalMeshComponent* SkelMesh = GetMesh();
	FVector Hold;
	if (SkelMesh->GetSkeletalMeshAsset() && SkelMesh->GetBoneIndex(GrabHandBone) != INDEX_NONE)
	{
		Hold = SkelMesh->GetSocketLocation(GrabHandBone);
	}
	else if (SkelMesh->GetSkeletalMeshAsset() && SkelMesh->GetBoneIndex(FallbackGrabBone) != INDEX_NONE)
	{
		Hold = SkelMesh->GetSocketLocation(FallbackGrabBone);
	}
	else
	{
		// Sin modelo: en alto, delante de la cama.
		const UCapsuleComponent* Capsule = GetCapsuleComponent();
		Hold = GetActorLocation() + GetActorForwardVector() * (Capsule->GetScaledCapsuleRadius() + 60.f)
			+ FVector(0.f, 0.f, Capsule->GetScaledCapsuleHalfHeight() + 80.f * FMath::Clamp(GrabTime / GrabHoldTime, 0.f, 1.f));
	}
	// Nunca por debajo de su altura de pie (la pinza baja casi hasta el suelo).
	Hold.Z = FMath::Max(Hold.Z, GrabStandZ);
	return Hold;
}

void ADreamBedBoss::UpdateGrab(float DeltaSeconds)
{
	ADreamPlayerCharacter* Player = GrabbedPlayer.Get();
	if (!Player)
	{
		GrabbedPlayer.Reset();
		return;
	}
	// Si la cortan (postura rota, muerte, pausa) o Kroker muere en la pinza, lo suelta sin lanzarlo.
	const FDreamEnemyMove* Move = GetCurrentMove();
	if (Player->IsDead() || IsDead() || bFallingIntoHole || !bIsAttacking || !Move || Move->Kind != EDreamMoveKind::Grab)
	{
		ReleasePlayer(false);
		return;
	}
	GrabTime += DeltaSeconds;
	Player->SetActorLocation(FMath::VInterpTo(Player->GetActorLocation(), GetGrabHoldLocation(), DeltaSeconds, 14.f));
	if (GrabTime >= GrabHoldTime)
	{
		ReleasePlayer(true);
	}
}

void ADreamBedBoss::ReleasePlayer(bool bThrow)
{
	ADreamPlayerCharacter* Player = GrabbedPlayer.Get();
	GrabbedPlayer.Reset();
	if (!Player)
	{
		return;
	}

	Player->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Player->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
	{
		Player->EnableInput(PC);
	}
	if (!bThrow || Player->IsDead())
	{
		return;
	}

	// Lo lanza hacia delante, pero no a un agujero: ya es bastante castigo.
	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	const FVector PlayerFoot = Player->GetActorLocation() - FVector(0.f, 0.f, Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	FVector ThrowDir = Forward;
	for (const float Yaw : { 0.f, 45.f, -45.f, 90.f, -90.f })
	{
		const FVector Candidate = Forward.RotateAngleAxis(Yaw, FVector::UpVector);
		if (!IsHoleAt(PlayerFoot + Candidate * 450.f) && !IsHoleAt(PlayerFoot + Candidate * 250.f))
		{
			ThrowDir = Candidate;
			break;
		}
	}
	Player->ReceiveDreamHit(GrabThrowDamage, 40.f, ThrowDir, GrabThrowKnockback, this);
	Player->ApplyHitStop(HitStopHeavy);
	OnPlayerThrown();
}

// --- Terremoto y agujeros ---------------------------------------------------------------------

void ADreamBedBoss::OnCustomMove(const FDreamEnemyMove& Move, ADreamPlayerCharacter* Player)
{
	// Golpe alrededor (empuja a Kroker si está pegado) y deforma el sueño.
	if (Player && IsPlayerInMoveArea(Move, Player))
	{
		ApplyMoveHit(Move, Player);
	}
	const int32 Opened = OpenDreamHoles(HolesPerQuake + FMath::Max(CurrentPhase - 1, 0));
	if (Opened > 0)
	{
		OnDreamQuake(Opened);
	}
}

int32 ADreamBedBoss::OpenDreamHoles(int32 Count)
{
	ADreamPlayerCharacter* Player = GetPlayer();
	if (Count <= 0 || !Player)
	{
		return 0;
	}

	auto DistanceToHole = [](const ADreamHole* Hole, const FVector& Location)
	{
		const FVector Extent = Hole->HoleArea->GetScaledBoxExtent();
		const FVector Local = Hole->HoleArea->GetComponentTransform().InverseTransformPositionNoScale(Location);
		const float DX = FMath::Max(FMath::Abs(Local.X) - Extent.X, 0.f);
		const float DY = FMath::Max(FMath::Abs(Local.Y) - Extent.Y, 0.f);
		return FMath::Sqrt(DX * DX + DY * DY);
	};

	// Candidatos: cerrados, ni debajo de Kroker ni debajo de la Cama. Primero los más cercanos a Kroker (le meten prisa).
	const FVector PlayerLocation = Player->GetActorLocation();
	const float BossClearance = GetCapsuleComponent()->GetScaledCapsuleRadius() + 60.f;
	TArray<ADreamHole*> Candidates;
	for (ADreamHole* Hole : ArenaHoles)
	{
		if (!Hole || Hole->IsOpen() || !Hole->HoleArea)
		{
			continue;
		}
		if (DistanceToHole(Hole, PlayerLocation) < HoleSafeDistance || DistanceToHole(Hole, GetActorLocation()) < BossClearance)
		{
			continue;
		}
		Candidates.Add(Hole);
	}
	Candidates.Sort([&](const ADreamHole& A, const ADreamHole& B)
	{
		return FVector::DistSquared2D(A.GetActorLocation(), PlayerLocation) < FVector::DistSquared2D(B.GetActorLocation(), PlayerLocation);
	});

	int32 Opened = 0;
	for (ADreamHole* Hole : Candidates)
	{
		if (Opened >= Count)
		{
			break;
		}
		Hole->Open();
		OpenedHoles.AddUnique(Hole);
		++Opened;
	}
	if (Opened > 0)
	{
		GetWorldTimerManager().SetTimer(HoleCloseTimer, this, &ADreamBedBoss::CloseDreamHoles, HoleOpenSeconds, false);
	}
	return Opened;
}

void ADreamBedBoss::CloseDreamHoles()
{
	GetWorldTimerManager().ClearTimer(HoleCloseTimer);
	for (const TWeakObjectPtr<ADreamHole>& Hole : OpenedHoles)
	{
		if (Hole.IsValid())
		{
			Hole->Close();
		}
	}
	OpenedHoles.Reset();
}

// --- Reacciones -------------------------------------------------------------------------------

void ADreamBedBoss::OnChargeBlocked(const FDreamEnemyMove& Move)
{
	// Se ha estampado contra la pared: aturdida, sin postura y con los ojos a tiro.
	Attributes->ApplyPoiseDamage(Attributes->MaxPoise * 0.5f);
	SetExposed(ChargeCrashExposeTime);
	ApplyStun(ChargeCrashStun);
}

void ADreamBedBoss::OnMoveFinished(const FDreamEnemyMove& Move, bool bInterrupted)
{
	if (Move.Kind == EDreamMoveKind::Grab && GrabbedPlayer.IsValid())
	{
		ReleasePlayer(!bInterrupted);
	}
}

void ADreamBedBoss::OnPhaseEntered(int32 NewPhase)
{
	ReleasePlayer(false);
	Super::OnPhaseEntered(NewPhase);

	// Al entrar en la fase 2 ruge y deforma el sueño por primera vez.
	if (NewPhase >= 1)
	{
		PlayDreamAnim(EDreamAnim::AttackHeavy, PhaseTransitionTime, false, false, false, 0.1f, 0.2f);
		const int32 Opened = OpenDreamHoles(HolesPerQuake + NewPhase - 1);
		if (Opened > 0)
		{
			OnDreamQuake(Opened);
		}
	}
}

void ADreamBedBoss::UpdateEyeGlow()
{
	// Los ojos brillan más en cada fase y mucho más cuando está expuesta.
	const float Glow = 1.f + CurrentPhase * 0.6f + (IsExposed() ? 2.f : 0.f);
	if (!FMath::IsNearlyEqual(Glow, LastEyeGlow) && GetMesh()->GetSkeletalMeshAsset())
	{
		GetMesh()->SetScalarParameterValueOnMaterials(EyeGlowParameter, Glow);
		LastEyeGlow = Glow;
	}
}

// --- Muerte y reinicio ------------------------------------------------------------------------

void ADreamBedBoss::HandleDeath(AActor* Killer, EDreamDeathCause Cause)
{
	ReleasePlayer(false);
	CloseDreamHoles();

	// Si se cae sola a un agujero tras esquivarla, la victoria también es de Kroker.
	AActor* Credit = Killer ? Killer : GetRecentAttacker();
	if (!Credit)
	{
		Credit = GetPlayer();
	}
	Super::HandleDeath(Credit, Cause);
	OnBossDefeated(Cause == EDreamDeathCause::DreamHole);
}

void ADreamBedBoss::ResetEnemy()
{
	ReleasePlayer(false);
	CloseDreamHoles();
	Super::ResetEnemy();
	bFightStarted = false;
	LastEyeGlow = -1.f;
	UpdateEyeGlow();
}

#undef LOCTEXT_NAMESPACE
