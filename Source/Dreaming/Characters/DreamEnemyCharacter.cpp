#include "Characters/DreamEnemyCharacter.h"

#include "AIController.h"
#include "Characters/DreamPlayerCharacter.h"
#include "Combat/DreamAttributeComponent.h"
#include "Core/DreamingGameMode.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "World/DreamHole.h"
#include "Components/CapsuleComponent.h"
#include "TimerManager.h"

ADreamEnemyCharacter::ADreamEnemyCharacter()
{
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AAIController::StaticClass();

	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 360.f, 0.f);
	GetCharacterMovement()->MaxWalkSpeed = 320.f;

	PlaceholderColor = FLinearColor(0.7f, 0.15f, 0.2f);

	// Los enemigos avisan el golpe más que el jugador: da tiempo a esquivar o bloquear.
	UnarmedHitDelay = 0.45f;
	UnarmedRecovery = 1.05f;
}

void ADreamEnemyCharacter::BeginPlay()
{
	if (bOnlyDefeatedByHoles)
	{
		// Acorazado: gris metálico para distinguirlo mientras no haya modelo.
		PlaceholderColor = FLinearColor(0.25f, 0.27f, 0.32f);
	}

	Super::BeginPlay();

	HomeTransform = GetActorTransform();

	if (bOnlyDefeatedByHoles)
	{
		Attributes->DamageTakenMultiplier = 0.f;
		KnockbackResistance = FMath::Max(KnockbackResistance, 0.85f);
	}

	if (ADreamingGameMode* GM = GetWorld()->GetAuthGameMode<ADreamingGameMode>())
	{
		GM->OnWorldReset.AddDynamic(this, &ADreamEnemyCharacter::HandleWorldReset);
	}
}

void ADreamEnemyCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bUseSimpleAI && !bAIPaused && !bDefeated && !IsDead() && !bFallingIntoHole)
	{
		TickSimpleAI(DeltaSeconds);
	}
}

namespace
{
	/** Último ataque de cualquier enemigo del mundo: así no atacan todos en el mismo instante. */
	TWeakObjectPtr<UWorld> GLastGroupAttackWorld;
	double GLastGroupAttackTime = -100.0;
	constexpr double MinTimeBetweenGroupAttacks = 0.55;
}

bool ADreamEnemyCharacter::IsHoleAt(const FVector& FootLocation) const
{
	for (TActorIterator<ADreamHole> It(GetWorld()); It; ++It)
	{
		if (It->IsFootOverHole(FootLocation))
		{
			return true;
		}
	}
	return false;
}

bool ADreamEnemyCharacter::CanTakeAttackSlot() const
{
	UWorld* World = GetWorld();
	if (GLastGroupAttackWorld.Get() != World)
	{
		GLastGroupAttackWorld = World;
		GLastGroupAttackTime = -100.0;
	}
	if (World->GetTimeSeconds() - GLastGroupAttackTime < MinTimeBetweenGroupAttacks)
	{
		return false;
	}
	int32 Attacking = 0;
	for (TActorIterator<ADreamEnemyCharacter> It(World); It; ++It)
	{
		if (*It != this && It->bIsAttacking && !It->IsDead())
		{
			++Attacking;
		}
	}
	return Attacking < MaxSimultaneousAttackers;
}

void ADreamEnemyCharacter::MarkGroupAttack()
{
	GLastGroupAttackWorld = GetWorld();
	GLastGroupAttackTime = GetWorld()->GetTimeSeconds();
}

void ADreamEnemyCharacter::FaceTowards(const FVector& Direction, float DeltaSeconds, float DegreesPerSecond)
{
	if (Direction.IsNearlyZero())
	{
		return;
	}
	const FRotator Target(0.f, Direction.Rotation().Yaw, 0.f);
	SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), Target, DeltaSeconds, DegreesPerSecond));
}

void ADreamEnemyCharacter::SetStrafing(bool bStrafe)
{
	// Rodeando: mira al jugador y se mueve de lado. Persiguiendo: gira hacia donde anda.
	GetCharacterMovement()->bOrientRotationToMovement = !bStrafe;
}

void ADreamEnemyCharacter::TickSimpleAI(float DeltaSeconds)
{
	AttackCooldownLeft = FMath::Max(AttackCooldownLeft - DeltaSeconds, 0.f);
	StrafeTimeLeft -= DeltaSeconds;

	ADreamPlayerCharacter* Player = Cast<ADreamPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Player || Player->IsDead())
	{
		bEngaged = false;
		SetStrafing(false);
		return;
	}

	const FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
	const FVector Dir = ToPlayer.GetSafeNormal2D();
	const float Distance = ToPlayer.Size2D();

	// Cargando el golpe: corrige un poco la dirección, como en los soulslike (se puede esquivar hacia un lado).
	if (bIsAttacking)
	{
		if (IsAttackWindingUp())
		{
			FaceTowards(Dir, DeltaSeconds, AttackTrackingRate);
			if (bLunging)
			{
				// Embestida: avanza en la segunda mitad de la carga, hasta quedarse pegado.
				LungeTime += DeltaSeconds;
				const float Windup = FMath::Max(UnarmedHitDelay * 1.3f, 0.1f);
				const float GapNow = Distance - GetCapsuleComponent()->GetScaledCapsuleRadius() - Player->GetCapsuleComponent()->GetScaledCapsuleRadius();
				if (LungeTime > Windup * 0.4f && GapNow > 20.f)
				{
					const FVector Fwd = GetActorForwardVector().GetSafeNormal2D();
					const float Speed = LungeDistance / (Windup * 0.6f);
					GetCharacterMovement()->Velocity = FVector(Fwd.X * Speed, Fwd.Y * Speed, GetCharacterMovement()->Velocity.Z);
				}
			}
		}
		return;
	}
	bLunging = false;
	if (IsBusy() || Attributes->IsPoiseBroken())
	{
		return;
	}

	// Correa: si Kroker sale de su zona, deja de perseguirlo y vuelve a casa (sin tirarse a los agujeros).
	if (IsOutsideLeash(Player->GetActorLocation()))
	{
		if (bEngaged)
		{
			bEngaged = false;
			AggroDelayLeft = -1.f;
			SetStrafing(false);
		}
		const FVector ToHome = (HomeTransform.GetLocation() - GetActorLocation()) * FVector(1.f, 1.f, 0.f);
		if (ToHome.Size2D() > 80.f)
		{
			const FVector HomeDir = ToHome.GetSafeNormal2D();
			const FVector HomeFoot = GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
			const float Probe = GetCapsuleComponent()->GetScaledCapsuleRadius() + 80.f;
			if (!IsHoleAt(HomeFoot + HomeDir * Probe))
			{
				AddMovementInput(HomeDir);
			}
			else
			{
				// Rodea el agujero por el lado que esté libre.
				const FVector Side = FVector::CrossProduct(HomeDir, FVector::UpVector);
				if (!IsHoleAt(HomeFoot + Side * Probe))
				{
					AddMovementInput(Side, 0.8f);
				}
				else if (!IsHoleAt(HomeFoot - Side * Probe))
				{
					AddMovementInput(-Side, 0.8f);
				}
			}
		}
		else
		{
			FaceTowards(Dir, DeltaSeconds, TurnRate * 0.5f);
		}
		return;
	}

	// Detección: tarda un momento en reaccionar y deja de perseguir si el jugador se aleja mucho.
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

	// Distancia de borde a borde de las cápsulas: la misma que usa el golpe.
	const float MyRadius = GetCapsuleComponent()->GetScaledCapsuleRadius();
	const float Gap = Distance - MyRadius - Player->GetCapsuleComponent()->GetScaledCapsuleRadius();
	const FVector Foot = GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	const bool bWantsToAttack = AttackCooldownLeft <= 0.f && CanTakeAttackSlot();

	const bool bLungeReady = bPlanLunge && LungeDistance > 0.f;
	const float ApproachRange = bWantsToAttack ? (bLungeReady ? AttackRange + LungeDistance * 0.8f : AttackRange) : StandoffDistance;
	if (Gap > ApproachRange)
	{
		// Se acerca. No se tira solo a los agujeros: solo caen si los empujan.
		SetStrafing(false);
		if (!IsHoleAt(Foot + Dir * (MyRadius + 80.f)))
		{
			AddMovementInput(Dir, 1.f);
		}
		else
		{
			// Rodea el agujero por un lado.
			const FVector Side = FVector::CrossProduct(Dir, FVector::UpVector);
			if (!IsHoleAt(Foot + Side * 120.f))
			{
				AddMovementInput(Side, 0.8f);
			}
			FaceTowards(Dir, DeltaSeconds, TurnRate);
		}
		return;
	}

	SetStrafing(true);
	FaceTowards(Dir, DeltaSeconds, TurnRate);

	// A tiro, mirándolo y con turno libre: ataca.
	const float Facing = FVector::DotProduct(GetActorForwardVector().GetSafeNormal2D(), Dir);
	// Embestida desde más lejos (ataque pesado que avanza).
	if (bWantsToAttack && bLungeReady && Gap > AttackRange * 0.5f && Gap <= AttackRange + LungeDistance && Facing > 0.9f)
	{
		if (IsHoleAt(Foot + Dir * (MyRadius + LungeDistance)))
		{
			bPlanLunge = false; // no embiste hacia un agujero
		}
		else if (TryAttack(true))
		{
			bLunging = true;
			bPlanLunge = FMath::FRand() < LungeChance;
			LungeTime = 0.f;
			AttackCooldownLeft = AttackCooldown * FMath::FRandRange(1.f, 1.4f);
			GLastGroupAttackTime = GetWorld()->GetTimeSeconds();
			return;
		}
	}
	if (bWantsToAttack && Gap <= AttackRange && Facing > 0.85f)
	{
		if (TryAttack(FMath::FRand() < HeavyAttackChance))
		{
			bPlanLunge = FMath::FRand() < LungeChance;
			AttackCooldownLeft = AttackCooldown * FMath::FRandRange(0.8f, 1.3f);
			GLastGroupAttackTime = GetWorld()->GetTimeSeconds();
		}
		return;
	}

	// Esperando turno: rodea despacio al jugador, guardando la distancia.
	if (StrafeTimeLeft <= 0.f)
	{
		StrafeSign = FMath::RandBool() ? 1.f : -1.f;
		StrafeTimeLeft = FMath::FRandRange(1.f, 2.4f);
	}
	FVector Move = FVector::CrossProduct(Dir, FVector::UpVector) * StrafeSign * 0.4f;
	if (Gap < StandoffDistance * 0.55f)
	{
		Move -= Dir * 0.5f; // demasiado cerca: retrocede un poco
	}
	if (IsHoleAt(Foot + Move.GetSafeNormal2D() * (MyRadius + 60.f)))
	{
		StrafeSign = -StrafeSign;
		return;
	}
	if (!Move.IsNearlyZero())
	{
		AddMovementInput(Move.GetSafeNormal2D(), FMath::Min(Move.Size(), 1.f));
	}
}

void ADreamEnemyCharacter::SetAIPaused(bool bPaused)
{
	bAIPaused = bPaused;
	if (bPaused && !IsDead())
	{
		InterruptAttack();
		GetCharacterMovement()->StopMovementImmediately();
	}
}

void ADreamEnemyCharacter::HandleDeath(AActor* Killer, EDreamDeathCause Cause)
{
	Super::HandleDeath(Killer, Cause);

	bDefeated = true;

	// Recompensa al jugador, también si lo hemos tirado a un agujero.
	ADreamPlayerCharacter* Player = Cast<ADreamPlayerCharacter>(Killer);
	if (!Player)
	{
		Player = Cast<ADreamPlayerCharacter>(GetRecentAttacker());
	}
	if (Player)
	{
		Player->AddReality(RealityReward);
		Player->NotifyEnemyDefeated();
	}

	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();

	const float HideDelay = (Cause == EDreamDeathCause::Damage) ? CorpseDuration : 0.1f;
	GetWorldTimerManager().SetTimer(CorpseTimer, this, &ADreamEnemyCharacter::HideCorpse, HideDelay, false);
}

void ADreamEnemyCharacter::HideCorpse()
{
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	SetActorTickEnabled(false);
}

void ADreamEnemyCharacter::HandleWorldReset()
{
	if (bDefeated && !bRespawnsOnReset)
	{
		return;
	}
	ResetEnemy();
}

void ADreamEnemyCharacter::ResetEnemy()
{
	GetWorldTimerManager().ClearTimer(CorpseTimer);
	ResetFallState();

	SetActorLocationAndRotation(HomeTransform.GetLocation(), HomeTransform.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	SetActorTickEnabled(true);

	Attributes->RestoreAll();
	bDefeated = false;
	bEngaged = false;
	AggroDelayLeft = -1.f;
	AttackCooldownLeft = 0.f;
	SetStrafing(false);

	OnEnemyReset();
}

bool ADreamEnemyCharacter::IsOutsideLeash(const FVector& PlayerLocation) const
{
	if (!LeashExtent.IsNearlyZero())
	{
		return FMath::Abs(PlayerLocation.X - LeashCenter.X) > LeashExtent.X || FMath::Abs(PlayerLocation.Y - LeashCenter.Y) > LeashExtent.Y;
	}
	return LeashDistance > 0.f && FVector::Dist2D(PlayerLocation, HomeTransform.GetLocation()) > LeashDistance;
}
