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

	if (bUseSimpleAI && !bDefeated && !IsDead() && !bFallingIntoHole)
	{
		TickSimpleAI(DeltaSeconds);
	}
}

void ADreamEnemyCharacter::TickSimpleAI(float DeltaSeconds)
{
	AttackCooldownLeft = FMath::Max(AttackCooldownLeft - DeltaSeconds, 0.f);

	ADreamPlayerCharacter* Player = Cast<ADreamPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Player || Player->IsDead() || IsBusy() || Attributes->IsPoiseBroken())
	{
		return;
	}

	const FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
	const float Distance = ToPlayer.Size2D();
	if (Distance > AggroRange)
	{
		return;
	}

	// Distancia de borde a borde de las cápsulas: la misma que usa el golpe.
	const float Gap = Distance - GetCapsuleComponent()->GetScaledCapsuleRadius() - Player->GetCapsuleComponent()->GetScaledCapsuleRadius();
	if (Gap > AttackRange)
	{
		// No se tira solo a los agujeros: solo caen si los empujan.
		const FVector Dir = ToPlayer.GetSafeNormal2D();
		const FVector Foot = GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		const FVector Probe = Foot + Dir * (GetCapsuleComponent()->GetScaledCapsuleRadius() + 80.f);
		bool bHoleAhead = false;
		for (TActorIterator<ADreamHole> It(GetWorld()); It; ++It)
		{
			if (It->IsFootOverHole(Probe))
			{
				bHoleAhead = true;
				break;
			}
		}
		if (!bHoleAhead)
		{
			AddMovementInput(Dir, 1.f);
		}
		else
		{
			// Rodea el agujero por un lado.
			const FVector Side = FVector::CrossProduct(Dir, FVector::UpVector);
			const FVector SideProbe = Foot + Side * 120.f;
			bool bSideBlocked = false;
			for (TActorIterator<ADreamHole> It(GetWorld()); It; ++It)
			{
				if (It->IsFootOverHole(SideProbe))
				{
					bSideBlocked = true;
					break;
				}
			}
			if (!bSideBlocked)
			{
				AddMovementInput(Side, 0.8f);
			}
			SetActorRotation(FRotator(0.f, ToPlayer.Rotation().Yaw, 0.f));
		}
		return;
	}

	// En rango: encara al jugador y ataca cuando acabe la pausa.
	SetActorRotation(FRotator(0.f, ToPlayer.Rotation().Yaw, 0.f));
	if (AttackCooldownLeft <= 0.f && TryAttack(FMath::FRand() < HeavyAttackChance))
	{
		AttackCooldownLeft = AttackCooldown;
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
	AttackCooldownLeft = 0.f;

	OnEnemyReset();
}
