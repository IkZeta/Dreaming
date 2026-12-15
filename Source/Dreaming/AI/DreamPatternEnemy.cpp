#include "AI/DreamPatternEnemy.h"

#include "Characters/DreamPlayerCharacter.h"
#include "Combat/DreamAttributeComponent.h"
#include "Combat/DreamProjectile.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "World/DreamHole.h"

ADreamPatternEnemy::ADreamPatternEnemy()
{
}

void ADreamPatternEnemy::BeginPlay()
{
	Super::BeginPlay();

	MoveCooldowns.Init(0.f, Moves.Num());
	Attributes->OnHealthChanged.AddDynamic(this, &ADreamPatternEnemy::HandleHealthChanged);
}

// --- Utilidades -------------------------------------------------------------------

ADreamPlayerCharacter* ADreamPatternEnemy::GetPlayer() const
{
	return Cast<ADreamPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
}

FVector ADreamPatternEnemy::GetFootLocation() const
{
	return GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

float ADreamPatternEnemy::GetEdgeGap(const ADreamPlayerCharacter* Player) const
{
	if (!Player)
	{
		return BIG_NUMBER;
	}
	return FVector::Dist2D(Player->GetActorLocation(), GetActorLocation())
		- GetCapsuleComponent()->GetScaledCapsuleRadius() - Player->GetCapsuleComponent()->GetScaledCapsuleRadius();
}

float ADreamPatternEnemy::GetWindupScale() const
{
	return PhaseWindupScale.IsValidIndex(CurrentPhase) ? FMath::Clamp(PhaseWindupScale[CurrentPhase], 0.3f, 2.f) : 1.f;
}

FName ADreamPatternEnemy::GetCurrentMoveName() const
{
	const FDreamEnemyMove* Move = GetCurrentMove();
	return Move ? Move->Name : NAME_None;
}

int32 ADreamPatternEnemy::FindMoveIndex(FName MoveName) const
{
	if (MoveName.IsNone())
	{
		return INDEX_NONE;
	}
	return Moves.IndexOfByPredicate([MoveName](const FDreamEnemyMove& Move) { return Move.Name == MoveName; });
}

ADreamHole* ADreamPatternEnemy::FindNearestOpenHole(const FVector& Location, float MaxDistance) const
{
	ADreamHole* Best = nullptr;
	float BestDistance = MaxDistance;
	for (TActorIterator<ADreamHole> It(GetWorld()); It; ++It)
	{
		if (!It->IsOpen() || !It->HoleArea)
		{
			continue;
		}
		// Distancia al borde de la caja del agujero (no a su centro): un agujero grande "está cerca" antes.
		const FVector Center = It->HoleArea->GetComponentLocation();
		const FVector Extent = It->HoleArea->GetScaledBoxExtent();
		const FVector Local = It->HoleArea->GetComponentTransform().InverseTransformPositionNoScale(Location);
		const float DX = FMath::Max(FMath::Abs(Local.X) - Extent.X, 0.f);
		const float DY = FMath::Max(FMath::Abs(Local.Y) - Extent.Y, 0.f);
		const float Distance = FMath::Sqrt(DX * DX + DY * DY);
		if (Distance < BestDistance && FMath::Abs(Center.Z - Location.Z) < 600.f)
		{
			BestDistance = Distance;
			Best = *It;
		}
	}
	return Best;
}

ADreamHole* ADreamPatternEnemy::FindHoleBehind(const ADreamPlayerCharacter* Player) const
{
	if (!Player || HoleBehindPlayerDistance <= 0.f)
	{
		return nullptr;
	}
	TArray<ADreamHole*, TInlineAllocator<8>> OpenHoles;
	for (TActorIterator<ADreamHole> It(GetWorld()); It; ++It)
	{
		if (It->IsOpen())
		{
			OpenHoles.Add(*It);
		}
	}
	if (OpenHoles.Num() == 0)
	{
		return nullptr;
	}
	const FVector Dir = (Player->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	const FVector PlayerFoot = Player->GetActorLocation() - FVector(0.f, 0.f, Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	for (float Step = 80.f; Step <= HoleBehindPlayerDistance; Step += 80.f)
	{
		const FVector Probe = PlayerFoot + Dir * Step;
		for (ADreamHole* Hole : OpenHoles)
		{
			if (Hole->IsFootOverHole(Probe))
			{
				return Hole;
			}
		}
	}
	return nullptr;
}

// --- Fases y exposición --------------------------------------------------------------

void ADreamPatternEnemy::HandleHealthChanged(float Current, float Max)
{
	if (Max <= 0.f || IsDead())
	{
		return;
	}
	const float Fraction = Current / Max;
	int32 NewPhase = 0;
	for (const float Threshold : PhaseHealthThresholds)
	{
		if (Fraction <= Threshold)
		{
			++NewPhase;
		}
	}
	// Las fases solo avanzan (curarse no le devuelve a la anterior).
	if (NewPhase > CurrentPhase)
	{
		CurrentPhase = NewPhase;
		OnPhaseEntered(NewPhase);
	}
}

void ADreamPatternEnemy::OnPhaseEntered(int32 NewPhase)
{
	if (PhaseTransitionTime > 0.f)
	{
		EndMove(true);
		InterruptAttack();
		PhaseTransitionLeft = PhaseTransitionTime;
		GetCharacterMovement()->StopMovementImmediately();
	}
	PlannedMoveIndex = INDEX_NONE;
	OnPhaseChanged(NewPhase);
}

void ADreamPatternEnemy::SetExposed(float Seconds)
{
	const bool bWasExposed = IsExposed();
	ExposedTimeLeft = FMath::Max(ExposedTimeLeft, Seconds);
	if (!bWasExposed && IsExposed())
	{
		OnExposedChanged(true);
	}
}

// --- Golpes recibidos ------------------------------------------------------------------

void ADreamPatternEnemy::ReceiveDreamHit(float Damage, float PoiseDamage, FVector Direction, float KnockbackForce, AActor* HitInstigator)
{
	if (IsExposed())
	{
		Damage *= ExposedDamageMultiplier;
		PoiseDamage *= ExposedPoiseMultiplier;
	}

	// Súper armadura: durante el aviso y el golpe de ciertos ataques, y mientras cambia de fase.
	bool bArmored = PhaseTransitionLeft > 0.f;
	if (const FDreamEnemyMove* Move = GetCurrentMove())
	{
		if (Move->bHyperArmor && Move->Kind != EDreamMoveKind::Dodge && MoveTime < Move->Windup * MoveTimeScale + Move->ActiveTime)
		{
			bArmored = true;
		}
	}

	const bool bSavedFlinch = bFlinchOnHit;
	if (bArmored)
	{
		bFlinchOnHit = false;
		KnockbackForce *= 0.3f;
	}
	Super::ReceiveDreamHit(Damage, PoiseDamage, Direction, KnockbackForce, HitInstigator);
	bFlinchOnHit = bSavedFlinch;
}

// --- Bucle principal -------------------------------------------------------------------

void ADreamPatternEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds); // aquí dentro corre TickSimpleAI

	// Si la IA no corre (pausa, muerte, caída), no deja un golpe a medias.
	const bool bAIRunning = bUseSimpleAI && !bAIPaused && !bDefeated && !IsDead() && !bFallingIntoHole;
	if (!bAIRunning && CurrentMoveIndex != INDEX_NONE)
	{
		EndMove(true);
	}

	if (ExposedTimeLeft > 0.f)
	{
		ExposedTimeLeft -= DeltaSeconds;
		if (ExposedTimeLeft <= 0.f)
		{
			ExposedTimeLeft = 0.f;
			OnExposedChanged(false);
		}
	}
}

void ADreamPatternEnemy::TickSimpleAI(float DeltaSeconds)
{
	AttackCooldownLeft = FMath::Max(AttackCooldownLeft - DeltaSeconds, 0.f);
	StrafeTimeLeft -= DeltaSeconds;
	RetreatTimeLeft -= DeltaSeconds;
	DodgeCooldownLeft -= DeltaSeconds;
	PlannedMoveAge += DeltaSeconds;
	if (MoveCooldowns.Num() != Moves.Num())
	{
		MoveCooldowns.SetNumZeroed(Moves.Num());
	}
	for (float& Cooldown : MoveCooldowns)
	{
		Cooldown = FMath::Max(Cooldown - DeltaSeconds, 0.f);
	}

	ADreamPlayerCharacter* Player = GetPlayer();

	// ¿Acaba Kroker de empezar un ataque? (para esquivarlo)
	const bool bPlayerWindingUp = Player && Player->IsAttackWindingUp();
	const bool bPlayerStartedAttack = bPlayerWindingUp && !bSawPlayerWindup;
	bSawPlayerWindup = bPlayerWindingUp;

	if (CurrentMoveIndex != INDEX_NONE)
	{
		TickMove(DeltaSeconds, Player);
		return;
	}

	if (!Player || Player->IsDead())
	{
		bEngaged = false;
		SetStrafing(false);
		return;
	}

	const FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
	const FVector Dir = ToPlayer.GetSafeNormal2D();
	const float Distance = ToPlayer.Size2D();

	if (PhaseTransitionLeft > 0.f)
	{
		PhaseTransitionLeft -= DeltaSeconds;
		FaceTowards(Dir, DeltaSeconds, TurnRate * 0.5f);
		return;
	}

	if (IsBusy() || Attributes->IsPoiseBroken())
	{
		return;
	}

	// Correa: fuera de su zona deja de perseguir y vuelve a casa.
	if (IsOutsideLeash(Player->GetActorLocation()))
	{
		if (bEngaged)
		{
			bEngaged = false;
			AggroDelayLeft = -1.f;
			SetStrafing(false);
		}
		ReturnHome(DeltaSeconds, Dir);
		return;
	}

	// Detección con un instante de reacción.
	if (!bEngaged)
	{
		if (Distance > AggroRange)
		{
			return;
		}
		if (AggroDelayLeft < 0.f)
		{
			AggroDelayLeft = AggroReactionTime;
		}
		AggroDelayLeft -= DeltaSeconds;
		FaceTowards(Dir, DeltaSeconds, TurnRate * 0.5f);
		if (AggroDelayLeft > 0.f)
		{
			return;
		}
		bEngaged = true;
		AttackCooldownLeft = FMath::Max(AttackCooldownLeft, FMath::FRandRange(0.2f, 0.6f));
	}
	else if (Distance > AggroRange * 1.6f)
	{
		bEngaged = false;
		AggroDelayLeft = -1.f;
		SetStrafing(false);
		return;
	}

	const float Gap = GetEdgeGap(Player);

	if (TryReactiveDodge(Player, Gap, bPlayerStartedAttack))
	{
		return;
	}

	const bool bSlotFree = bIgnoreAttackSlots || CanTakeAttackSlot();
	const bool bWantsToAttack = AttackCooldownLeft <= 0.f && RetreatTimeLeft <= 0.f && bSlotFree;

	if (bWantsToAttack)
	{
		const bool bPlanStale = PlannedMoveIndex == INDEX_NONE || !Moves.IsValidIndex(PlannedMoveIndex)
			|| !CanUseMove(Moves[PlannedMoveIndex]) || PlannedMoveAge > 3.f;
		if (bPlanStale)
		{
			PlannedMoveIndex = PickMove(Gap, false, Player);
			PlannedMoveAge = 0.f;
		}
		else if (PlannedMoveAge > 1.2f)
		{
			// Lleva rato sin llegar a tiro: si tiene otro golpe que ya alcanza, lo usa.
			const FDreamEnemyMove& Planned = Moves[PlannedMoveIndex];
			if (Gap < Planned.MinRange || Gap > Planned.MaxRange)
			{
				const int32 InRange = PickMove(Gap, true, Player);
				if (InRange != INDEX_NONE)
				{
					PlannedMoveIndex = InRange;
				}
			}
		}
	}

	if (bWantsToAttack && Moves.IsValidIndex(PlannedMoveIndex))
	{
		const FDreamEnemyMove& Planned = Moves[PlannedMoveIndex];
		if (Gap >= Planned.MinRange && Gap <= Planned.MaxRange)
		{
			SetStrafing(true);
			FaceTowards(Dir, DeltaSeconds, TurnRate);
			const float Facing = FVector::DotProduct(GetActorForwardVector().GetSafeNormal2D(), Dir);
			const bool bFacingOk = Planned.ArcDegrees >= 300.f || Facing > 0.85f;
			if (bFacingOk && StartMove(PlannedMoveIndex))
			{
				PlannedMoveIndex = INDEX_NONE;
			}
			return;
		}
		if (Gap > Planned.MaxRange)
		{
			SetStrafing(false);
			MoveAvoidingHoles(Dir, 1.f);
		}
		else
		{
			// Demasiado cerca para este golpe (los de lejos): retrocede mirándolo.
			SetStrafing(true);
			FaceTowards(Dir, DeltaSeconds, TurnRate);
			MoveAvoidingHoles(-Dir, 0.8f);
		}
		return;
	}

	// Esperando turno (o huyendo tras golpear): guarda la distancia rodeándolo.
	if (Gap > StandoffDistance * 1.4f && RetreatTimeLeft <= 0.f)
	{
		SetStrafing(false);
		MoveAvoidingHoles(Dir, 1.f);
		return;
	}
	Strafe(DeltaSeconds, Player, Dir, Gap);
}

void ADreamPatternEnemy::MoveAvoidingHoles(const FVector& Direction, float Scale)
{
	const FVector MoveDir = Direction.GetSafeNormal2D();
	if (MoveDir.IsNearlyZero())
	{
		return;
	}
	const FVector Foot = GetFootLocation();
	const float Probe = GetCapsuleComponent()->GetScaledCapsuleRadius() + 80.f;
	if (!IsHoleAt(Foot + MoveDir * Probe))
	{
		AddMovementInput(MoveDir, Scale);
		return;
	}
	// Rodea el agujero por el lado que esté libre.
	const FVector Side = FVector::CrossProduct(MoveDir, FVector::UpVector);
	if (!IsHoleAt(Foot + Side * Probe))
	{
		AddMovementInput(Side, Scale * 0.8f);
	}
	else if (!IsHoleAt(Foot - Side * Probe))
	{
		AddMovementInput(-Side, Scale * 0.8f);
	}
}

void ADreamPatternEnemy::ReturnHome(float DeltaSeconds, const FVector& DirToPlayer)
{
	const FVector ToHome = (HomeTransform.GetLocation() - GetActorLocation()) * FVector(1.f, 1.f, 0.f);
	if (ToHome.Size2D() > 80.f)
	{
		SetStrafing(false);
		MoveAvoidingHoles(ToHome, 1.f);
	}
	else
	{
		FaceTowards(DirToPlayer, DeltaSeconds, TurnRate * 0.5f);
	}
}

void ADreamPatternEnemy::Strafe(float DeltaSeconds, ADreamPlayerCharacter* Player, const FVector& Dir, float Gap)
{
	SetStrafing(true);
	FaceTowards(Dir, DeltaSeconds, TurnRate);

	const FVector Side = FVector::CrossProduct(Dir, FVector::UpVector);
	if (StrafeTimeLeft <= 0.f)
	{
		StrafeSign = FMath::RandBool() ? 1.f : -1.f;
		StrafeTimeLeft = FMath::FRandRange(1.f, 2.4f);

		// Busca el ángulo de empuje: ponerse al otro lado del jugador respecto al agujero más cercano.
		if (bSeeksPushAngles)
		{
			if (ADreamHole* Hole = FindNearestOpenHole(Player->GetActorLocation(), 900.f))
			{
				const FVector HoleCenter = Hole->HoleArea->GetComponentLocation();
				const FVector Desired = Player->GetActorLocation() + (Player->GetActorLocation() - HoleCenter).GetSafeNormal2D() * (Gap + 150.f);
				const FVector ToDesired = (Desired - GetActorLocation()) * FVector(1.f, 1.f, 0.f);
				if (ToDesired.Size2D() > 120.f)
				{
					StrafeSign = FVector::DotProduct(Side, ToDesired) >= 0.f ? 1.f : -1.f;
				}
			}
		}
	}

	const float StrafeSpeed = bSeeksPushAngles ? 0.6f : 0.4f;
	FVector Move = Side * StrafeSign * StrafeSpeed;
	const bool bRetreating = RetreatTimeLeft > 0.f && Gap < StandoffDistance;
	if (Gap < StandoffDistance * 0.55f || bRetreating)
	{
		Move -= Dir * (bRetreating ? 0.9f : 0.5f); // demasiado cerca (o huyendo tras golpear): se aparta
	}

	// No se queda con un agujero a la espalda: da un paso hacia delante.
	const FVector Foot = GetFootLocation();
	const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
	if (IsHoleAt(Foot - Dir * (Radius + 90.f)))
	{
		Move += Dir * 0.7f;
	}

	if (IsHoleAt(Foot + Move.GetSafeNormal2D() * (Radius + 60.f)))
	{
		StrafeSign = -StrafeSign;
		return;
	}
	if (!Move.IsNearlyZero())
	{
		AddMovementInput(Move.GetSafeNormal2D(), FMath::Min(Move.Size(), 1.f));
	}
}

// --- Elección de golpes ------------------------------------------------------------------

int32 ADreamPatternEnemy::PickMove(float Gap, bool bRequireInRange, const ADreamPlayerCharacter* Player) const
{
	bool bCheckedHole = false;
	bool bHoleBehind = false;

	TArray<TPair<int32, float>, TInlineAllocator<16>> Candidates;
	float TotalWeight = 0.f;
	for (int32 Index = 0; Index < Moves.Num(); ++Index)
	{
		const FDreamEnemyMove& Move = Moves[Index];
		if (Move.Kind == EDreamMoveKind::Dodge || Move.bComboOnly)
		{
			continue;
		}
		if (CurrentPhase < Move.MinPhase || CurrentPhase > Move.MaxPhase)
		{
			continue;
		}
		if (MoveCooldowns.IsValidIndex(Index) && MoveCooldowns[Index] > 0.f)
		{
			continue;
		}
		if (!CanUseMove(Move))
		{
			continue;
		}
		const bool bInRange = Gap >= Move.MinRange && Gap <= Move.MaxRange;
		if (bRequireInRange && !bInRange)
		{
			continue;
		}

		float Weight = Move.Weight;
		if (!FMath::IsNearlyEqual(Move.HoleBehindPlayerWeight, 1.f))
		{
			if (!bCheckedHole)
			{
				bHoleBehind = FindHoleBehind(Player) != nullptr;
				bCheckedHole = true;
			}
			if (bHoleBehind)
			{
				Weight *= Move.HoleBehindPlayerWeight;
			}
		}
		if (!bRequireInRange && bInRange)
		{
			Weight *= 2.5f; // prefiere lo que ya alcanza
		}
		if (Weight <= 0.f)
		{
			continue;
		}
		Candidates.Emplace(Index, Weight);
		TotalWeight += Weight;
	}

	if (Candidates.Num() == 0)
	{
		return INDEX_NONE;
	}
	float Roll = FMath::FRand() * TotalWeight;
	for (const TPair<int32, float>& Candidate : Candidates)
	{
		Roll -= Candidate.Value;
		if (Roll <= 0.f)
		{
			return Candidate.Key;
		}
	}
	return Candidates.Last().Key;
}

bool ADreamPatternEnemy::TryReactiveDodge(ADreamPlayerCharacter* Player, float Gap, bool bPlayerStartedAttack)
{
	if (!bPlayerStartedAttack || ReactiveDodgeChance <= 0.f || DodgeCooldownLeft > 0.f || Gap > 260.f)
	{
		return false;
	}
	DodgeCooldownLeft = 1.2f;
	if (FMath::FRand() >= ReactiveDodgeChance)
	{
		return false;
	}
	for (int32 Index = 0; Index < Moves.Num(); ++Index)
	{
		const FDreamEnemyMove& Move = Moves[Index];
		if (Move.Kind == EDreamMoveKind::Dodge && CurrentPhase >= Move.MinPhase && CurrentPhase <= Move.MaxPhase
			&& (!MoveCooldowns.IsValidIndex(Index) || MoveCooldowns[Index] <= 0.f) && CanUseMove(Move))
		{
			return StartMove(Index);
		}
	}
	return false;
}

bool ADreamPatternEnemy::StartMoveByName(FName MoveName)
{
	if (CurrentMoveIndex != INDEX_NONE || IsBusy())
	{
		return false;
	}
	return StartMove(FindMoveIndex(MoveName));
}

// --- Ejecución de golpes --------------------------------------------------------------------

bool ADreamPatternEnemy::StartMove(int32 Index)
{
	if (!Moves.IsValidIndex(Index) || IsDead() || bFallingIntoHole || GetCharacterMovement()->IsFalling())
	{
		return false;
	}
	const FDreamEnemyMove& Move = Moves[Index];

	CurrentMoveIndex = Index;
	MoveTime = 0.f;
	MoveTimeScale = GetWindupScale();
	bMoveActivated = false;
	bMoveHitLanded = false;
	MoveBlockedTime = 0.f;
	MoveDirection = GetActorForwardVector().GetSafeNormal2D();
	LastTickLocation = GetActorLocation();

	if (Move.Kind == EDreamMoveKind::Dodge)
	{
		bIsDodging = true;
	}
	else
	{
		bIsAttacking = true;
		if (!bIgnoreAttackSlots)
		{
			MarkGroupAttack();
		}
	}
	SetStrafing(true);

	if (Move.Anim != EDreamAnim::None)
	{
		const float Total = Move.Windup * MoveTimeScale + Move.ActiveTime + Move.Recovery;
		PlayDreamAnim(Move.Anim, FMath::Max(Total, 0.1f), false, false, false, 0.08f, 0.15f);
	}
	OnMoveStarted(Move.Name);
	return true;
}

void ADreamPatternEnemy::TickMove(float DeltaSeconds, ADreamPlayerCharacter* Player)
{
	const FDreamEnemyMove& Move = Moves[CurrentMoveIndex];
	const bool bDodge = Move.Kind == EDreamMoveKind::Dodge;

	// Cortado desde fuera (parry, postura rota, aturdimiento).
	if (bDodge ? !bIsDodging : !bIsAttacking)
	{
		EndMove(true);
		return;
	}

	MoveTime += DeltaSeconds;
	const float Windup = Move.Windup * MoveTimeScale;
	const float ActiveEnd = Windup + Move.ActiveTime;
	const float Total = ActiveEnd + Move.Recovery;

	const FVector DirToPlayer = Player ? (Player->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() : GetActorForwardVector();

	// Aviso: corrige la dirección (se puede esquivar hacia un lado).
	if (MoveTime < Windup)
	{
		if (Player && !bDodge)
		{
			FaceTowards(DirToPlayer, DeltaSeconds, Move.TrackingRate);
		}
		return;
	}

	if (!bMoveActivated)
	{
		bMoveActivated = true;
		MoveDirection = GetActorForwardVector().GetSafeNormal2D();
		LastTickLocation = GetActorLocation();
		if (bDodge)
		{
			// Hacia atrás, abriéndose un poco a un lado; si hay un agujero detrás, solo de lado.
			const FVector Back = -DirToPlayer;
			const FVector Side = FVector::CrossProduct(DirToPlayer, FVector::UpVector) * (FMath::RandBool() ? 1.f : -1.f);
			MoveDirection = (Back + Side * 0.6f).GetSafeNormal2D();
			const float Probe = GetCapsuleComponent()->GetScaledCapsuleRadius() + Move.Advance;
			if (IsHoleAt(GetFootLocation() + MoveDirection * Probe))
			{
				MoveDirection = IsHoleAt(GetFootLocation() + Side * Probe) ? -Side : Side;
			}
		}

		OnMoveActive(Move.Name);
		switch (Move.Kind)
		{
		case EDreamMoveKind::Projectile:
			if (Player)
			{
				FireMoveProjectiles(Move, Player);
			}
			break;
		case EDreamMoveKind::Custom:
			OnCustomMove(Move, Player);
			break;
		case EDreamMoveKind::Grab:
			if (Player && IsPlayerInMoveArea(Move, Player) && !Player->IsDodgeInvulnerable() && !Player->Attributes->bInvulnerable)
			{
				bMoveHitLanded = true;
				if (!TryGrab(Move, Player))
				{
					ApplyMoveHit(Move, Player);
				}
			}
			break;
		default:
			break;
		}
		// TryGrab o un Custom pueden acabar el golpe por su cuenta.
		if (CurrentMoveIndex == INDEX_NONE)
		{
			return;
		}
	}

	if (MoveTime < ActiveEnd)
	{
		// Avance (paso, salto, embestida o esquiva).
		if (Move.Advance > 0.f && Move.ActiveTime > 0.f)
		{
			const float Speed = Move.Advance / Move.ActiveTime;
			bool bStop = false;
			if (!bDodge && Move.Kind != EDreamMoveKind::Charge && Player && GetEdgeGap(Player) < 15.f)
			{
				bStop = true; // pegado al jugador: no lo atraviesa
			}
			if (!Move.bIgnoreHoles && IsHoleAt(GetFootLocation() + MoveDirection * (GetCapsuleComponent()->GetScaledCapsuleRadius() + 60.f)))
			{
				bStop = true; // no se tira solo
			}
			if (Move.Kind == EDreamMoveKind::Charge && bMoveHitLanded)
			{
				bStop = true; // ya le ha dado: frena
			}
			UCharacterMovementComponent* MoveComp = GetCharacterMovement();
			if (!bStop)
			{
				MoveComp->Velocity = FVector(MoveDirection.X * Speed, MoveDirection.Y * Speed, MoveComp->Velocity.Z);
			}

			// Embestida contra una pared: se queda clavada.
			if (Move.Kind == EDreamMoveKind::Charge && !bStop && DeltaSeconds > KINDA_SMALL_NUMBER)
			{
				const float Moved = FVector::Dist2D(GetActorLocation(), LastTickLocation);
				const float Expected = Speed * DeltaSeconds;
				MoveBlockedTime = (Moved < Expected * 0.25f) ? MoveBlockedTime + DeltaSeconds : 0.f;
				if (MoveBlockedTime > 0.12f && MoveTime > Windup + 0.15f)
				{
					MoveComp->StopMovementImmediately();
					MoveTime = ActiveEnd; // pasa directamente a la recuperación
					OnChargeBlocked(Move);
					LastTickLocation = GetActorLocation();
					return;
				}
			}
		}
		LastTickLocation = GetActorLocation();

		if ((Move.Kind == EDreamMoveKind::Melee || Move.Kind == EDreamMoveKind::Charge) && !bMoveHitLanded && Player && IsPlayerInMoveArea(Move, Player))
		{
			bMoveHitLanded = true;
			ApplyMoveHit(Move, Player);
			if (Move.Kind == EDreamMoveKind::Charge)
			{
				UCharacterMovementComponent* MoveComp = GetCharacterMovement();
				MoveComp->Velocity = FVector(MoveComp->Velocity.X * 0.2f, MoveComp->Velocity.Y * 0.2f, MoveComp->Velocity.Z);
			}
		}
		return;
	}

	if (MoveTime >= Total)
	{
		EndMove(false);
	}
}

void ADreamPatternEnemy::EndMove(bool bInterrupted)
{
	if (CurrentMoveIndex == INDEX_NONE)
	{
		return;
	}
	const int32 Index = CurrentMoveIndex;
	const FDreamEnemyMove Move = Moves.IsValidIndex(Index) ? Moves[Index] : FDreamEnemyMove();
	CurrentMoveIndex = INDEX_NONE;

	if (Move.Kind == EDreamMoveKind::Dodge)
	{
		bIsDodging = false;
	}
	else if (bIsAttacking)
	{
		bIsAttacking = false;
	}
	if (MoveCooldowns.IsValidIndex(Index))
	{
		MoveCooldowns[Index] = Move.Cooldown;
	}
	PlannedMoveIndex = INDEX_NONE;

	OnMoveFinished(Move, bInterrupted);

	if (bInterrupted || IsDead())
	{
		AttackCooldownLeft = FMath::Max(AttackCooldownLeft, AttackCooldown * 0.5f);
		return;
	}

	if (Move.ExposeTime > 0.f)
	{
		SetExposed(Move.ExposeTime);
	}

	if (Move.Kind == EDreamMoveKind::Dodge)
	{
		// Tras esquivar, contraataca enseguida.
		AttackCooldownLeft = FMath::Min(AttackCooldownLeft, 0.25f);
		return;
	}

	AttackCooldownLeft = AttackCooldown * FMath::FRandRange(0.8f, 1.25f);
	if (bRetreatAfterAttack)
	{
		RetreatTimeLeft = FMath::FRandRange(0.7f, 1.1f);
	}

	// Combo: encadena el siguiente si el jugador sigue a tiro.
	if (!Move.ComboNext.IsNone() && FMath::FRand() < Move.ComboChance)
	{
		const int32 Next = FindMoveIndex(Move.ComboNext);
		ADreamPlayerCharacter* Player = GetPlayer();
		if (Moves.IsValidIndex(Next) && Player && !Player->IsDead() && CanUseMove(Moves[Next])
			&& CurrentPhase >= Moves[Next].MinPhase && CurrentPhase <= Moves[Next].MaxPhase
			&& GetEdgeGap(Player) <= Moves[Next].MaxRange + 60.f)
		{
			if (StartMove(Next))
			{
				RetreatTimeLeft = 0.f;
			}
		}
	}
}

bool ADreamPatternEnemy::IsPlayerInMoveArea(const FDreamEnemyMove& Move, const ADreamPlayerCharacter* Player) const
{
	if (!Player || Player->IsDead())
	{
		return false;
	}
	const float Gap = GetEdgeGap(Player);
	if (Gap > Move.Reach)
	{
		return false;
	}

	const FVector ToTarget = Player->GetActorLocation() - GetActorLocation();
	const float VerticalGap = FMath::Abs(ToTarget.Z) - GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	if (VerticalGap > 60.f)
	{
		return false;
	}

	if (Move.ArcDegrees < 359.f)
	{
		const float Facing = FVector::DotProduct(GetActorForwardVector().GetSafeNormal2D(), ToTarget.GetSafeNormal2D());
		const float HalfArcCos = FMath::Cos(FMath::DegreesToRadians(Move.ArcDegrees * 0.5f));
		if (Facing < (Gap < 20.f ? 0.f : HalfArcCos))
		{
			return false;
		}
	}

	// Sin atravesar paredes.
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DreamEnemyMove), false, this);
	Params.AddIgnoredActor(Player);
	return !GetWorld()->LineTraceSingleByChannel(Hit, GetActorLocation(), Player->GetActorLocation(), ECC_Visibility, Params);
}

void ADreamPatternEnemy::ApplyMoveHit(const FDreamEnemyMove& Move, ADreamPlayerCharacter* Player)
{
	if (!Player || Player->IsDead() || Player->IsDodgeInvulnerable() || Player->Attributes->bInvulnerable)
	{
		return; // esquivado con la voltereta
	}
	if (Move.bUnblockable && Player->IsBlocking())
	{
		Player->StopBlocking();
	}
	const FVector Direction = (Player->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	Player->ReceiveDreamHit(Move.Damage, Move.PoiseDamage, Direction, Move.Knockback, this);

	const float HitStop = Move.Damage >= 70.f ? HitStopHeavy : HitStopLight;
	Player->ApplyHitStop(HitStop);
	if (CurrentMoveIndex != INDEX_NONE && bIsAttacking)
	{
		ApplyHitStop(HitStop);
	}
	NotifyHitLanded(Player);
}

void ADreamPatternEnemy::FireMoveProjectiles(const FDreamEnemyMove& Move, ADreamPlayerCharacter* Player)
{
	const float HalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Start = GetActorLocation() + GetActorForwardVector() * (GetCapsuleComponent()->GetScaledCapsuleRadius() + 30.f) + FVector(0.f, 0.f, HalfHeight * 0.4f);
	const int32 Count = FMath::Max(Move.ProjectileCount, 1);
	for (int32 I = 0; I < Count; ++I)
	{
		const float Yaw = Count > 1 ? FMath::Lerp(-Move.ProjectileSpreadDegrees * 0.5f, Move.ProjectileSpreadDegrees * 0.5f, I / float(Count - 1)) : 0.f;
		SpawnMoveProjectile(Move, Player, Start, Yaw);
	}
}

ADreamProjectile* ADreamPatternEnemy::SpawnMoveProjectile(const FDreamEnemyMove& Move, ADreamPlayerCharacter* Player, const FVector& Start,
	float YawOffsetDegrees, UStaticMesh* ProjectileMesh, const FVector& MeshScale)
{
	UWorld* World = GetWorld();
	if (!World || !Player)
	{
		return nullptr;
	}

	// Apunta un poco por delante de donde va Kroker (sin adivinar del todo: se puede esquivar cambiando de dirección).
	FVector Target = Player->GetActorLocation();
	const float FlightTime = FVector::Dist(Start, Target) / FMath::Max(Move.ProjectileSpeed, 100.f);
	Target += Player->GetVelocity() * FVector(1.f, 1.f, 0.f) * FlightTime * 0.6f;

	FVector Velocity = (Target - Start).GetSafeNormal() * Move.ProjectileSpeed;
	if (Move.ProjectileArc > 0.f)
	{
		FVector Suggested;
		if (UGameplayStatics::SuggestProjectileVelocity_CustomArc(this, Suggested, Start, Target, 0.f, FMath::Clamp(1.f - Move.ProjectileArc, 0.05f, 0.95f)))
		{
			Velocity = Suggested;
		}
	}
	Velocity = Velocity.RotateAngleAxis(YawOffsetDegrees, FVector::UpVector);

	const FTransform SpawnTransform(Velocity.Rotation(), Start);
	ADreamProjectile* Projectile = World->SpawnActorDeferred<ADreamProjectile>(ADreamProjectile::StaticClass(), SpawnTransform, this, this,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Projectile)
	{
		return nullptr;
	}
	Projectile->InitHit(Move.Damage, Move.PoiseDamage, Move.Knockback);
	Projectile->Movement->bInitialVelocityInLocalSpace = false;
	Projectile->Movement->InitialSpeed = 0.f;
	Projectile->Movement->MaxSpeed = 0.f; // sin límite
	Projectile->Movement->Velocity = Velocity;
	Projectile->Movement->ProjectileGravityScale = Move.ProjectileArc > 0.f ? 1.f : 0.f;
	if (ProjectileMesh)
	{
		Projectile->Mesh->SetStaticMesh(ProjectileMesh);
		Projectile->Mesh->SetRelativeScale3D(MeshScale);
	}
	Projectile->FinishSpawning(SpawnTransform);
	return Projectile;
}

// --- Muerte y reinicio -------------------------------------------------------------------

void ADreamPatternEnemy::HandleDeath(AActor* Killer, EDreamDeathCause Cause)
{
	EndMove(true);
	Super::HandleDeath(Killer, Cause);
}

void ADreamPatternEnemy::ResetEnemy()
{
	EndMove(true);
	Super::ResetEnemy();

	CurrentPhase = 0;
	PhaseTransitionLeft = 0.f;
	RetreatTimeLeft = 0.f;
	DodgeCooldownLeft = 0.f;
	PlannedMoveIndex = INDEX_NONE;
	MoveCooldowns.Init(0.f, Moves.Num());
	if (ExposedTimeLeft > 0.f)
	{
		ExposedTimeLeft = 0.f;
		OnExposedChanged(false);
	}
}
