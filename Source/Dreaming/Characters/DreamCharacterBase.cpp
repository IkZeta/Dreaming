#include "Characters/DreamCharacterBase.h"

#include "Engine/SkeletalMesh.h"
#include "Core/DreamAssets.h"
#include "Animation/AnimMontage.h"
#include "Engine/StaticMesh.h"

#include "Combat/DreamAttributeComponent.h"
#include "Combat/DreamProjectile.h"
#include "Combat/DreamWeaponData.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Segundos durante los que un golpe "cuenta" para dar crédito si la víctima cae a un agujero. */
	constexpr float AttackerCreditWindow = 6.f;
}

ADreamCharacterBase::ADreamCharacterBase()
{
	PrimaryActorTick.bCanEverTick = true;

	Attributes = CreateDefaultSubobject<UDreamAttributeComponent>(TEXT("Attributes"));

	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
	WeaponMesh->SetupAttachment(GetMesh());
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

	PlaceholderBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderBody"));
	PlaceholderBody->SetupAttachment(RootComponent);
	PlaceholderBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlaceholderBody->SetRelativeScale3D(FVector(0.8f, 0.8f, 1.9f));
	if (CylinderMesh.Succeeded())
	{
		PlaceholderBody->SetStaticMesh(CylinderMesh.Object);
	}

	PlaceholderNose = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderNose"));
	PlaceholderNose->SetupAttachment(RootComponent);
	PlaceholderNose->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlaceholderNose->SetRelativeLocation(FVector(42.f, 0.f, 55.f));
	PlaceholderNose->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.15f));
	if (CubeMesh.Succeeded())
	{
		PlaceholderNose->SetStaticMesh(CubeMesh.Object);
	}
}

void ADreamCharacterBase::RefreshPlaceholderColor()
{
	for (UStaticMeshComponent* Part : { PlaceholderBody.Get(), PlaceholderNose.Get() })
	{
		if (Part && Part->GetStaticMesh())
		{
			if (UMaterialInstanceDynamic* MID = DreamAssets::CreatePlaceholderMID(Part))
			{
				// "Color" es el parámetro de /Engine/BasicShapes/BasicShapeMaterial.
				MID->SetVectorParameterValue(TEXT("Color"), PlaceholderColor);
			}
		}
	}
}

void ADreamCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	Attributes->OnDeath.AddDynamic(this, &ADreamCharacterBase::HandleDeath);
	ApplyModel();
	SnapToFloor();
	SetupAnimation();
	EquipWeapon(EquippedWeapon);

	const bool bHasRealMesh = GetMesh() && GetMesh()->GetSkeletalMeshAsset() != nullptr;
	PlaceholderBody->SetVisibility(!bHasRealMesh);
	PlaceholderNose->SetVisibility(!bHasRealMesh);
	if (!bHasRealMesh)
	{
		RefreshPlaceholderColor();
	}
}

bool ADreamCharacterBase::ApplyModel()
{
	if (GetMesh()->GetSkeletalMeshAsset())
	{
		return true; // ya tiene modelo (p. ej. puesto en un Blueprint)
	}
	USkeletalMesh* Model = nullptr;
	for (const TSoftObjectPtr<USkeletalMesh>* Candidate : { &ModelAsset, &FallbackModelAsset })
	{
		if (!Model && !Candidate->IsNull())
		{
			Model = DreamAssets::LoadSkeletal(*Candidate->ToSoftObjectPath().ToString());
		}
	}
	if (!Model)
	{
		return false;
	}

	// Al encoger la cápsula, bajamos al personaje lo mismo para que los pies sigan en el suelo,
	// y lo dejamos "cayendo" para que vuelva a buscar el suelo aunque esté quieto (si no, flota).
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	const float OldHalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	Capsule->SetCapsuleSize(ModelCapsuleRadius, ModelCapsuleHalfHeight);
	const float HeightDelta = OldHalfHeight - Capsule->GetScaledCapsuleHalfHeight();
	if (HeightDelta > KINDA_SMALL_NUMBER)
	{
		AddActorWorldOffset(FVector(0.f, 0.f, -HeightDelta));
	}
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	GetMesh()->SetSkeletalMesh(Model);
	// Si la malla tiene hueco bajo los pies (p. ej. Foox empieza 12 cm sobre su pivote), lo compensamos.
	const float LowestZ = FMath::Max(Model->GetImportedBounds().GetBox().Min.Z, 0.f);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -ModelCapsuleHalfHeight - LowestZ), FRotator(0.f, -90.f, 0.f));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	return true;
}

void ADreamCharacterBase::SnapToFloor()
{
	// Pone los pies en el suelo de debajo nada más aparecer (los spawns llevan algo de margen en Z).
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const float HalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Start = GetActorLocation();
	const FVector End = Start - FVector(0.f, 0.f, HalfHeight + 300.f);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DreamSnapToFloor), false, this);
	FHitResult Hit;
	if (World->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECC_WorldStatic,
		FCollisionShape::MakeSphere(GetCapsuleComponent()->GetScaledCapsuleRadius() * 0.5f), Params) && !Hit.bStartPenetrating)
	{
		const float FloorZ = Hit.ImpactPoint.Z;
		SetActorLocation(FVector(Start.X, Start.Y, FloorZ + HalfHeight + 1.f), false, nullptr, ETeleportType::TeleportPhysics);
	}
}

void ADreamCharacterBase::SetupAnimation()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp || !MeshComp->GetSkeletalMeshAsset())
	{
		return;
	}
	if (!MeshComp->GetAnimInstance() || MeshComp->GetAnimationMode() != EAnimationMode::AnimationBlueprint)
	{
		MeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		MeshComp->SetAnimInstanceClass(UDreamAnimInstance::StaticClass());
	}
	if (UDreamAnimInstance* Anim = GetDreamAnim())
	{
		Anim->ReloadAnimations();
		const float SizeScale = FMath::Max(ModelCapsuleHalfHeight / 78.f, 0.3f);
		Anim->WalkAnimSpeed = AnimWalkSpeed * SizeScale;
		Anim->RunAnimSpeed = AnimRunSpeed * SizeScale;
	}
}

UDreamAnimInstance* ADreamCharacterBase::GetDreamAnim() const
{
	return GetMesh() ? Cast<UDreamAnimInstance>(GetMesh()->GetAnimInstance()) : nullptr;
}

bool ADreamCharacterBase::PlayDreamAnim(EDreamAnim Action, float Duration, bool bLoop, bool bHold, bool bUpperBody,
	float BlendIn, float BlendOut, EDreamAnim NextLoop)
{
	UDreamAnimInstance* Anim = GetDreamAnim();
	return Anim && Anim->PlayAction(Action, Duration, bLoop, bHold, bUpperBody, BlendIn, BlendOut, NextLoop);
}

void ADreamCharacterBase::EquipWeapon(UDreamWeaponData* NewWeapon)
{
	EquippedWeapon = NewWeapon;

	WeaponMesh->SetStaticMesh(NewWeapon ? NewWeapon->Mesh.Get() : nullptr);
	if (NewWeapon)
	{
		if (GetMesh()->GetSkeletalMeshAsset())
		{
			WeaponMesh->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, NewWeapon->AttachSocket);
			// Con dedos (Kroker de Tripo) el arma cruza el puño en vez de seguir el hueso de la mano.
			FTransform InFist;
			if (DreamAssets::FistWeaponTransform(GetMesh()->GetSkeletalMeshAsset(), NewWeapon->AttachSocket, InFist))
			{
				WeaponMesh->SetRelativeLocationAndRotation(InFist.GetLocation(), InFist.GetRotation());
			}
		}
		else
		{
			// Sin modelo: el arma flota a la derecha del cuerpo provisional.
			WeaponMesh->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepRelativeTransform);
			WeaponMesh->SetRelativeLocation(FVector(30.f, 45.f, 10.f));
		}
		WeaponMesh->SetRelativeScale3D(NewWeapon->MeshScale);
	}
}

bool ADreamCharacterBase::IsDead() const
{
	return Attributes->IsDead();
}

bool ADreamCharacterBase::IsHostileTo(const ADreamCharacterBase* Other) const
{
	// Por defecto: el jugador contra todo lo demás. Los enemigos no se pegan entre ellos.
	return Other && Other != this && IsPlayerControlled() != Other->IsPlayerControlled();
}

AActor* ADreamCharacterBase::GetRecentAttacker() const
{
	const UWorld* World = GetWorld();
	if (World && World->GetTimeSeconds() - LastAttackerTime <= AttackerCreditWindow)
	{
		return LastAttacker.Get();
	}
	return nullptr;
}

// --- Ataques -------------------------------------------------------------

bool ADreamCharacterBase::TryAttack(bool bHeavy)
{
	if (IsDead() || IsBusy() || bFallingIntoHole || GetCharacterMovement()->IsFalling())
	{
		return false;
	}

	const UDreamWeaponData* Weapon = EquippedWeapon;
	const float StaminaCost = GetAttackStaminaCost(bHeavy);

	if (Weapon && Weapon->WeaponCategory == EDreamWeaponCategory::Magic)
	{
		// La magia necesita lucidez además de estamina.
		const float LucidityCost = GetAttackLucidityCost(bHeavy);
		if (Attributes->GetLucidity() < LucidityCost || !Attributes->HasStamina())
		{
			return false;
		}
		Attributes->ConsumeLucidity(LucidityCost);
	}

	if (!Attributes->ConsumeStamina(StaminaCost))
	{
		return false;
	}

	bIsAttacking = true;

	UAnimMontage* Montage = Weapon ? (bHeavy ? Weapon->HeavyAttackMontage : Weapon->LightAttackMontage).Get() : nullptr;
	// Destreza, cera amarilla y pegatinas aceleran el ataque entero (aviso y recuperación).
	const float Speed = FMath::Clamp(GetAttackSpeedMultiplier(), 0.5f, 2.f);
	const float HitDelay = (Weapon ? Weapon->HitDelay : UnarmedHitDelay * (bHeavy ? 1.3f : 1.f)) / Speed;
	const float Recovery = (Weapon ? Weapon->Recovery : UnarmedRecovery) * (bHeavy ? 1.4f : 1.f) / Speed;

	if (Montage)
	{
		PlayAnimMontage(Montage);
	}
	else
	{
		// Animación nativa: golpe de energía (bate, almohada, puño) o hechizo, ajustada a lo que dura el ataque.
		const bool bMagic = Weapon && Weapon->WeaponCategory == EDreamWeaponCategory::Magic;
		const EDreamAnim Action = bMagic ? (bHeavy ? EDreamAnim::CastHeavy : EDreamAnim::CastLight)
		                                 : (bHeavy ? EDreamAnim::AttackHeavy : EDreamAnim::AttackLight);
		const float Duration = FMath::Max(Recovery, HitDelay + 0.05f);
		if (!PlayDreamAnim(Action, Duration, false, false, true, 0.06f, 0.15f) && bMagic)
		{
			PlayDreamAnim(bHeavy ? EDreamAnim::AttackHeavy : EDreamAnim::AttackLight, Duration, false, false, true, 0.06f, 0.15f);
		}
	}
	OnAttackStarted(bHeavy);

	FTimerManager& Timers = GetWorldTimerManager();
	Timers.SetTimer(AttackHitTimer, FTimerDelegate::CreateUObject(this, &ADreamCharacterBase::ExecuteAttackHit, bHeavy), FMath::Max(HitDelay, 0.01f), false);
	Timers.SetTimer(AttackRecoveryTimer, this, &ADreamCharacterBase::FinishAttack, FMath::Max(Recovery, HitDelay + 0.05f), false);
	return true;
}

FDreamOutgoingHit ADreamCharacterBase::BuildAttackHit(bool bHeavy) const
{
	if (const UDreamWeaponData* Weapon = EquippedWeapon)
	{
		return Weapon->CalculateHit(Attributes->Stats, bHeavy, FDreamWeaponState());
	}
	FDreamOutgoingHit Hit;
	const float Damage = UnarmedDamage * (bHeavy ? 1.5f : 1.f);
	(UnarmedDamageType == EDreamDamageType::Magic ? Hit.MagicDamage : Hit.EnergyDamage) = Damage;
	Hit.Knockback = 300.f;
	Hit.PoiseDamage = 8.f;
	return Hit;
}

float ADreamCharacterBase::GetAttackStaminaCost(bool bHeavy) const
{
	return EquippedWeapon ? EquippedWeapon->GetStaminaCost(bHeavy) : 12.f;
}

float ADreamCharacterBase::GetAttackLucidityCost(bool bHeavy) const
{
	return EquippedWeapon ? EquippedWeapon->GetLucidityCost(bHeavy) : 0.f;
}

void ADreamCharacterBase::ExecuteAttackHit(bool bHeavy)
{
	if (IsDead())
	{
		return;
	}

	if (EquippedWeapon && EquippedWeapon->WeaponCategory == EDreamWeaponCategory::Magic)
	{
		PerformMagicShot(bHeavy);
	}
	else
	{
		PerformMeleeHit(bHeavy);
	}
}

void ADreamCharacterBase::PerformMeleeHit(bool bHeavy)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const UDreamWeaponData* Weapon = EquippedWeapon;
	const float Reach = Weapon ? Weapon->MeleeRange : 110.f;
	const float ArcDegrees = Weapon ? Weapon->GetMeleeArc(bHeavy) : (bHeavy ? 140.f : 110.f);
	const FDreamOutgoingHit Hit = BuildAttackHit(bHeavy);
	const float Knockback = Hit.Knockback;
	const float PoiseDmg = Hit.PoiseDamage;

	// Golpe en arco delante del personaje. El alcance se mide de borde a borde de las cápsulas,
	// así un enemigo grande se golpea desde la misma distancia "visual" que uno pequeño.
	const UCapsuleComponent* MyCapsule = GetCapsuleComponent();
	const float MyRadius = MyCapsule->GetScaledCapsuleRadius();
	const float MyHalfHeight = MyCapsule->GetScaledCapsuleHalfHeight();
	const FVector MyLocation = GetActorLocation();
	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	const float HalfArcCos = FMath::Cos(FMath::DegreesToRadians(ArcDegrees * 0.5f));

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DreamMelee), false, this);
	World->OverlapMultiByChannel(Overlaps, MyLocation, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(MyRadius + Reach + 150.f), Params);

	TSet<ADreamCharacterBase*> AlreadyHit;
	bool bLandedRiposte = false;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		ADreamCharacterBase* Target = Cast<ADreamCharacterBase>(Overlap.GetActor());
		if (!Target || AlreadyHit.Contains(Target) || !IsHostileTo(Target) || Target->IsDead())
		{
			continue;
		}

		const UCapsuleComponent* TargetCapsule = Target->GetCapsuleComponent();
		const FVector ToTarget = Target->GetActorLocation() - MyLocation;
		const float Gap = ToTarget.Size2D() - MyRadius - TargetCapsule->GetScaledCapsuleRadius();
		if (Gap > Reach)
		{
			continue; // demasiado lejos
		}

		// En arco por delante. Si está pegado a nosotros, vale con que no esté detrás.
		const float Facing = FVector::DotProduct(Forward, ToTarget.GetSafeNormal2D());
		if (Facing < (Gap < 20.f ? 0.f : HalfArcCos))
		{
			continue;
		}

		// A una altura alcanzable (no golpea a quien está en otro piso).
		const float VerticalGap = FMath::Abs(ToTarget.Z) - MyHalfHeight - TargetCapsule->GetScaledCapsuleHalfHeight();
		if (VerticalGap > 40.f)
		{
			continue;
		}

		// Sin atravesar paredes.
		FCollisionQueryParams WallParams(SCENE_QUERY_STAT(DreamMeleeWall), false, this);
		WallParams.AddIgnoredActor(Target);
		const FVector Chest = MyLocation + FVector(0.f, 0.f, MyHalfHeight * 0.3f);
		if (World->LineTraceTestByChannel(Chest, Target->GetActorLocation(), ECC_WorldStatic, WallParams))
		{
			continue;
		}

		AlreadyHit.Add(Target);
		// Contraataque: tras un parry, el primer golpe es crítico.
		const bool bRiposte = Target->RiposteOpenUntil > World->GetTimeSeconds();
		if (bRiposte)
		{
			Target->RiposteOpenUntil = -1.f;
			bLandedRiposte = true;
		}
		// El daño se resuelve contra las defensas de energía y magia de cada objetivo.
		const float Damage = Hit.ResolveDamageAgainst(Target);
		Target->ReceiveDreamHit(bRiposte ? Damage * RiposteDamageMultiplier : Damage, bRiposte ? PoiseDmg * 2.f : PoiseDmg,
			ToTarget.GetSafeNormal2D(), bRiposte ? Knockback * 1.5f : Knockback, this);
		if (Hit.LucidityOnHit > 0.f)
		{
			Attributes->RestoreLucidity(Hit.LucidityOnHit);
		}
		NotifyHitLanded(Target);
	}

	// Hitstop: atacante y víctimas se congelan un instante para que el impacto pese.
	if (AlreadyHit.Num() > 0)
	{
		const float Stop = bLandedRiposte ? 0.2f : (bHeavy ? HitStopHeavy : HitStopLight);
		if (bLandedRiposte)
		{
			NotifyRiposteLanded();
		}
		ApplyHitStop(Stop);
		for (ADreamCharacterBase* Target : AlreadyHit)
		{
			Target->ApplyHitStop(Stop);
		}
	}
}

void ADreamCharacterBase::PerformMagicShot(bool bHeavy)
{
	UWorld* World = GetWorld();
	const UDreamWeaponData* Weapon = EquippedWeapon;
	if (!World || !Weapon || !Weapon->ProjectileClass)
	{
		return;
	}

	const FVector SpawnLocation = GetActorLocation() + GetActorForwardVector() * 80.f + FVector(0.f, 0.f, 40.f);
	const FRotator SpawnRotation = GetActorRotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ADreamProjectile* Projectile = World->SpawnActor<ADreamProjectile>(Weapon->ProjectileClass, SpawnLocation, SpawnRotation, SpawnParams))
	{
		Projectile->InitTypedHit(BuildAttackHit(bHeavy));
		Projectile->ApplyWeaponShape(Weapon->ProjectileSpeed, Weapon->ProjectileScale);
	}
}

void ADreamCharacterBase::FinishAttack()
{
	bIsAttacking = false;
}

bool ADreamCharacterBase::IsAttackWindingUp() const
{
	return bIsAttacking && GetWorldTimerManager().IsTimerActive(AttackHitTimer);
}

void ADreamCharacterBase::InterruptAttack()
{
	FTimerManager& Timers = GetWorldTimerManager();
	Timers.ClearTimer(AttackHitTimer);
	Timers.ClearTimer(AttackRecoveryTimer);
	if (bIsAttacking)
	{
		bIsAttacking = false;
		if (UDreamAnimInstance* Anim = GetDreamAnim())
		{
			Anim->StopAction(0.1f);
		}
	}
}

void ADreamCharacterBase::ApplyStun(float Duration)
{
	if (IsDead() || bFallingIntoHole || Duration <= 0.f)
	{
		return;
	}
	InterruptAttack();
	StunTimeLeft = FMath::Max(StunTimeLeft, Duration);
	PlayDreamAnim(EDreamAnim::Hit, -1.f, false, false, false, 0.04f, 0.15f);
}

void ADreamCharacterBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (StunTimeLeft > 0.f)
	{
		StunTimeLeft = FMath::Max(StunTimeLeft - DeltaSeconds, 0.f);
	}
}

void ADreamCharacterBase::ApplyHitStop(float Duration)
{
	UWorld* World = GetWorld();
	if (!World || Duration <= 0.f || bFallingIntoHole)
	{
		return;
	}
	FTimerManager& Timers = GetWorldTimerManager();
	CustomTimeDilation = 0.03f;
	Timers.PauseTimer(AttackHitTimer);
	Timers.PauseTimer(AttackRecoveryTimer);
	// Si ya estaba congelado, alarga hasta el final del nuevo.
	const float Remaining = Timers.IsTimerActive(HitStopTimer) ? Timers.GetTimerRemaining(HitStopTimer) : 0.f;
	Timers.SetTimer(HitStopTimer, this, &ADreamCharacterBase::EndHitStop, FMath::Max(Duration, Remaining), false);
}

void ADreamCharacterBase::EndHitStop()
{
	CustomTimeDilation = 1.f;
	FTimerManager& Timers = GetWorldTimerManager();
	Timers.UnPauseTimer(AttackHitTimer);
	Timers.UnPauseTimer(AttackRecoveryTimer);
}

// --- Golpes y empujes ----------------------------------------------------

void ADreamCharacterBase::ReceiveDreamHit(float Damage, float PoiseDamage, FVector Direction, float KnockbackForce, AActor* HitInstigator)
{
	if (IsDead() || bFallingIntoHole || Attributes->bInvulnerable)
	{
		return;
	}

	if (HitInstigator)
	{
		LastAttacker = HitInstigator;
		LastAttackerTime = GetWorld()->GetTimeSeconds();
	}

	const bool bPoiseBroken = Attributes->ApplyPoiseDamage(PoiseDamage);
	const float DamageDone = Attributes->ApplyDamage(Damage, HitInstigator);

	if (!IsDead())
	{
		const float Force = bPoiseBroken
			? KnockbackForce * PoiseBrokenKnockbackMultiplier
			: KnockbackForce * (1.f - KnockbackResistance);
		ApplyKnockback(Direction, Force);

		// Postura rota (o enemigo pequeño): el golpe corta su ataque y lo deja aturdido un momento.
		const bool bFlinch = (bPoiseBroken || (bFlinchOnHit && DamageDone > 0.f)) && !bIsDodging;
		if (bFlinch)
		{
			ApplyStun(bPoiseBroken ? PoiseBreakStunDuration : FlinchDuration);
		}
		else if (!bIsAttacking && !bIsDodging)
		{
			// Encoge al recibir el golpe, salvo a mitad de un ataque o esquiva (no se corta la animación).
			PlayDreamAnim(EDreamAnim::Hit, -1.f, false, false, true, 0.05f, 0.15f);
		}
	}

	OnHitReceived(DamageDone, bPoiseBroken);
}

void ADreamCharacterBase::ApplyKnockback(FVector Direction, float Force)
{
	if (Force <= KINDA_SMALL_NUMBER || bFallingIntoHole)
	{
		return;
	}

	const FVector Dir = Direction.GetSafeNormal2D();
	// Un pequeño impulso hacia arriba evita que la fricción del suelo se coma el empuje.
	const FVector Launch = Dir * Force + FVector(0.f, 0.f, FMath::Min(Force * 0.2f, 250.f));
	LaunchCharacter(Launch, true, true);
}

// --- Agujeros ------------------------------------------------------------

void ADreamCharacterBase::FallIntoHole(ADreamHole* Hole, float FallDuration)
{
	if (bFallingIntoHole || bImmuneToHoles || IsDead())
	{
		return;
	}
	bFallingIntoHole = true;
	InterruptAttack();
	GetWorldTimerManager().ClearTimer(HitStopTimer);
	CustomTimeDilation = 1.f;

	// Deja de chocar con el suelo para caer de verdad por el agujero.
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	Capsule->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Ignore);
	Capsule->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Ignore);
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	GetCharacterMovement()->Velocity = FVector(0.f, 0.f, -200.f);

	PlayDreamAnim(EDreamAnim::FallHole, -1.f, true, false, false, 0.15f);
	OnStartedFalling();

	GetWorldTimerManager().SetTimer(FallTimer, this, &ADreamCharacterBase::FinishFall, FMath::Max(FallDuration, 0.05f), false);
}

void ADreamCharacterBase::FinishFall()
{
	Attributes->Kill(GetRecentAttacker(), EDreamDeathCause::DreamHole);
}

void ADreamCharacterBase::FellOutOfWorld(const UDamageType& DmgType)
{
	// No destruimos al actor: lo trata HandleDeath (el jugador reaparece).
	if (!IsDead())
	{
		Attributes->Kill(GetRecentAttacker(), EDreamDeathCause::OutOfWorld);
	}
}

void ADreamCharacterBase::ResetFallState()
{
	bFallingIntoHole = false;
	StunTimeLeft = 0.f;
	GetWorldTimerManager().ClearTimer(FallTimer);
	GetWorldTimerManager().ClearTimer(HitStopTimer);
	CustomTimeDilation = 1.f;

	UCapsuleComponent* Capsule = GetCapsuleComponent();
	Capsule->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Capsule->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);

	if (UDreamAnimInstance* Anim = GetDreamAnim())
	{
		Anim->ResetToLocomotion();
	}
}

void ADreamCharacterBase::HandleDeath(AActor* Killer, EDreamDeathCause Cause)
{
	FTimerManager& Timers = GetWorldTimerManager();
	Timers.ClearTimer(AttackHitTimer);
	Timers.ClearTimer(AttackRecoveryTimer);
	bIsAttacking = false;
	bIsDodging = false;
	StunTimeLeft = 0.f;

	// Al caer por un agujero sigue la animación de caída; si no, cae al suelo y se queda ahí.
	if (Cause != EDreamDeathCause::DreamHole)
	{
		PlayDreamAnim(EDreamAnim::Death, -1.f, false, true, false, 0.1f);
	}

	OnDied(Killer, Cause);
}
