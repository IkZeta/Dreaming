#include "AI/DreamArmatoste.h"

#include "Characters/DreamPlayerCharacter.h"
#include "Combat/DreamAttributeComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/DreamAssets.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ReferenceSkeleton.h"

#define LOCTEXT_NAMESPACE "DreamArmatoste"

ADreamArmatoste::ADreamArmatoste()
{
	EnemyName = LOCTEXT("Armatoste", "Armatoste");
	ModelAsset = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(DreamAssets::Armatoste));
	ModelCapsuleRadius = 90.f;
	ModelCapsuleHalfHeight = 158.f;
	BookMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(DreamAssets::StoryBook));

	// Acorazado: solo se le vence en un agujero.
	bOnlyDefeatedByHoles = true;
	RealityReward = 2000;
	Attributes->MaxPoise = 140.f;
	Attributes->PoiseBrokenDuration = 4.f;
	Attributes->PoiseRegenDelay = 3.f;
	PoiseBrokenKnockbackMultiplier = 2.5f;
	HitStopHeavy = 0.12f;

	GetCharacterMovement()->MaxWalkSpeed = 200.f;
	AggroRange = 1400.f;
	AttackCooldown = 2.f;
	StandoffDistance = 320.f;
	TurnRate = 180.f;
	MaxSimultaneousAttackers = 1;
	bSeeksPushAngles = true;
	HoleBehindPlayerDistance = 600.f;
	ExposedPoiseMultiplier = 2.f;

	FDreamEnemyMove Throw;
	Throw.Name = TEXT("BookThrow");
	Throw.Kind = EDreamMoveKind::Projectile;
	Throw.Anim = EDreamAnim::AttackLight;
	Throw.Windup = 0.7f;
	Throw.ActiveTime = 0.1f;
	Throw.Recovery = 0.7f;
	Throw.MinRange = 220.f;
	Throw.MaxRange = 1300.f;
	Throw.Damage = 35.f;
	Throw.PoiseDamage = 12.f;
	Throw.Knockback = 320.f;
	Throw.ProjectileArc = 0.3f;
	Throw.ProjectileSpeed = 1500.f;
	Throw.TrackingRate = 150.f;
	Throw.Weight = 2.f;
	Throw.ComboNext = TEXT("BookThrow");
	Throw.ComboChance = 0.3f;
	Moves.Add(Throw);

	FDreamEnemyMove Volley;
	Volley.Name = TEXT("BookVolley");
	Volley.Kind = EDreamMoveKind::Projectile;
	Volley.Anim = EDreamAnim::AttackHeavy;
	Volley.Windup = 1.f;
	Volley.ActiveTime = 0.1f;
	Volley.Recovery = 0.9f;
	Volley.MinRange = 320.f;
	Volley.MaxRange = 1200.f;
	Volley.Damage = 30.f;
	Volley.PoiseDamage = 10.f;
	Volley.Knockback = 280.f;
	Volley.ProjectileCount = 3;
	Volley.ProjectileSpreadDegrees = 32.f;
	Volley.ProjectileArc = 0.25f;
	Volley.ProjectileSpeed = 1400.f;
	Volley.TrackingRate = 120.f;
	Volley.Weight = 1.f;
	Volley.Cooldown = 5.f;
	Moves.Add(Volley);

	FDreamEnemyMove Slap;
	Slap.Name = TEXT("ArmSlap");
	Slap.Anim = EDreamAnim::AttackLight;
	Slap.Windup = 0.6f;
	Slap.ActiveTime = 0.12f;
	Slap.Recovery = 0.8f;
	Slap.MaxRange = 120.f;
	Slap.Reach = 150.f;
	Slap.ArcDegrees = 110.f;
	Slap.Damage = 50.f;
	Slap.PoiseDamage = 18.f;
	Slap.Knockback = 500.f;
	Slap.TrackingRate = 150.f;
	Slap.Weight = 2.f;
	Moves.Add(Slap);

	FDreamEnemyMove Sweep;
	Sweep.Name = TEXT("ArmSweep");
	Sweep.Anim = EDreamAnim::AttackHeavy;
	Sweep.Windup = 0.9f;
	Sweep.ActiveTime = 0.2f;
	Sweep.Recovery = 1.f;
	Sweep.MaxRange = 150.f;
	Sweep.Reach = 190.f;
	Sweep.ArcDegrees = 220.f;
	Sweep.Damage = 65.f;
	Sweep.PoiseDamage = 35.f;
	Sweep.Knockback = 1300.f;
	Sweep.TrackingRate = 90.f;
	Sweep.bHyperArmor = true;
	Sweep.Weight = 0.8f;
	Sweep.HoleBehindPlayerWeight = 5.f;
	Sweep.Cooldown = 3.f;
	Moves.Add(Sweep);

	FDreamEnemyMove Topple;
	Topple.Name = TEXT("Topple");
	Topple.Anim = EDreamAnim::AttackHeavy;
	Topple.Windup = 1.3f;
	Topple.ActiveTime = 0.15f;
	Topple.Recovery = 1.6f;
	Topple.MaxRange = 170.f;
	Topple.Reach = 230.f;
	Topple.ArcDegrees = 80.f;
	Topple.Damage = 120.f;
	Topple.PoiseDamage = 60.f;
	Topple.Knockback = 600.f;
	Topple.Advance = 90.f;
	Topple.TrackingRate = 70.f;
	Topple.bHyperArmor = true;
	Topple.bUnblockable = true;
	Topple.ExposeTime = 2.5f; // tirado hacia delante: los ojos a la vista y sin apoyo
	Topple.Weight = 0.6f;
	Topple.Cooldown = 8.f;
	Moves.Add(Topple);
}

void ADreamArmatoste::BeginPlay()
{
	Super::BeginPlay();

	BaseKnockbackResistance = KnockbackResistance;
	LoadedBookMesh = BookMesh.LoadSynchronous();

	// Libros del modelo: huesos book_XX, ordenados por nombre.
	BookBones.Reset();
	if (const USkeletalMesh* Model = GetMesh()->GetSkeletalMeshAsset())
	{
		const FReferenceSkeleton& RefSkeleton = Model->GetRefSkeleton();
		for (int32 Index = 0; Index < RefSkeleton.GetNum(); ++Index)
		{
			const FName BoneName = RefSkeleton.GetBoneName(Index);
			if (BoneName.ToString().StartsWith(BookBonePrefix))
			{
				BookBones.Add(BoneName);
			}
		}
		BookBones.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });
		if (BookBones.Num() > 0)
		{
			TotalBooks = BookBones.Num();
		}
	}
	else
	{
		BuildPlaceholderShelf();
	}

	BooksLeft = TotalBooks;
	RefreshBookVisuals();
}

float ADreamArmatoste::GetEyeExposure() const
{
	return TotalBooks > 0 ? 1.f - float(BooksLeft) / float(TotalBooks) : 1.f;
}

bool ADreamArmatoste::CanUseMove(const FDreamEnemyMove& Move) const
{
	if (Move.Kind == EDreamMoveKind::Projectile)
	{
		return BooksLeft >= FMath::Max(Move.ProjectileCount, 1);
	}
	return true;
}

FVector ADreamArmatoste::GetThrowStart()
{
	// Alterna las manos si el modelo las tiene.
	USkeletalMeshComponent* SkelMesh = GetMesh();
	const FName Hand = (NextHand++ % 2 == 0) ? RightHandBone : LeftHandBone;
	if (SkelMesh->GetSkeletalMeshAsset() && SkelMesh->GetBoneIndex(Hand) != INDEX_NONE)
	{
		return SkelMesh->GetSocketLocation(Hand) + GetActorForwardVector() * 30.f;
	}
	const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
	const float HalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const float Side = (NextHand % 2 == 0) ? 1.f : -1.f;
	return GetActorLocation() + GetActorForwardVector() * (Radius + 30.f) + GetActorRightVector() * Radius * 0.6f * Side + FVector(0.f, 0.f, HalfHeight * 0.5f);
}

void ADreamArmatoste::FireMoveProjectiles(const FDreamEnemyMove& Move, ADreamPlayerCharacter* Player)
{
	const int32 Count = FMath::Min(FMath::Max(Move.ProjectileCount, 1), BooksLeft);
	for (int32 I = 0; I < Count; ++I)
	{
		const float Yaw = Count > 1 ? FMath::Lerp(-Move.ProjectileSpreadDegrees * 0.5f, Move.ProjectileSpreadDegrees * 0.5f, I / float(Count - 1)) : 0.f;
		if (LoadedBookMesh)
		{
			SpawnMoveProjectile(Move, Player, GetThrowStart(), Yaw, LoadedBookMesh, FVector::OneVector);
		}
		else
		{
			// Sin modelo: un libro de cubo (30 x 22 x 5 cm).
			UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
			SpawnMoveProjectile(Move, Player, GetThrowStart(), Yaw, Cube, FVector(0.3f, 0.22f, 0.05f));
		}
	}
	RemoveBooks(Count);
}

void ADreamArmatoste::RemoveBooks(int32 Count)
{
	const int32 NewBooks = FMath::Clamp(BooksLeft - Count, 0, TotalBooks);
	if (NewBooks != BooksLeft)
	{
		BooksLeft = NewBooks;
		RefreshBookVisuals();
	}
}

void ADreamArmatoste::RefreshBookVisuals()
{
	const int32 Thrown = TotalBooks - BooksLeft;

	USkeletalMeshComponent* SkelMesh = GetMesh();
	for (int32 Index = 0; Index < BookBones.Num(); ++Index)
	{
		if (Index < Thrown)
		{
			SkelMesh->HideBoneByName(BookBones[Index], EPhysBodyOp::PBO_None);
		}
		else
		{
			SkelMesh->UnHideBoneByName(BookBones[Index]);
		}
	}
	if (SkelMesh->GetSkeletalMeshAsset())
	{
		SkelMesh->SetScalarParameterValueOnMaterials(EyeRevealParameter, GetEyeExposure());
	}

	for (int32 Index = 0; Index < PlaceholderBooks.Num(); ++Index)
	{
		if (PlaceholderBooks[Index])
		{
			PlaceholderBooks[Index]->SetVisibility(Index >= Thrown);
		}
	}

	OnBooksChanged(BooksLeft, TotalBooks);
}

void ADreamArmatoste::BuildPlaceholderShelf()
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (!Cube || !Sphere)
	{
		return;
	}
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	const float Radius = Capsule->GetUnscaledCapsuleRadius();
	const float HalfHeight = Capsule->GetUnscaledCapsuleHalfHeight();

	auto AddPiece = [this, Capsule](UStaticMesh* PieceMesh, const FVector& Location, const FVector& Scale, const FLinearColor& Color) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* Piece = NewObject<UStaticMeshComponent>(this);
		Piece->SetStaticMesh(PieceMesh);
		Piece->SetupAttachment(Capsule);
		Piece->SetRelativeLocation(Location);
		Piece->SetRelativeScale3D(Scale);
		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Piece->SetCastShadow(false);
		Piece->RegisterComponent();
		if (UMaterialInstanceDynamic* MID = DreamAssets::CreatePlaceholderMID(Piece))
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
		}
		return Piece;
	};

	// Ojos amarillos arriba, detrás de la primera fila de libros (se lanzan de arriba abajo).
	for (const float Side : { -1.f, 1.f })
	{
		AddPiece(Sphere, FVector(Radius * 0.8f, Side * Radius * 0.28f, HalfHeight * 0.55f), FVector(0.14f, 0.14f, 0.1f), FLinearColor(1.f, 0.83f, 0.42f));
	}

	// Libros de colores: TotalBooks repartidos en filas de 4, empezando por arriba.
	const FLinearColor BookColors[] = {
		FLinearColor(0.75f, 0.2f, 0.25f), FLinearColor(0.2f, 0.45f, 0.75f), FLinearColor(0.85f, 0.7f, 0.2f),
		FLinearColor(0.3f, 0.65f, 0.35f), FLinearColor(0.6f, 0.35f, 0.7f) };
	PlaceholderBooks.Reset();
	const int32 PerRow = 4;
	for (int32 Index = 0; Index < TotalBooks; ++Index)
	{
		const int32 Row = Index / PerRow;
		const int32 Col = Index % PerRow;
		const float Y = (Col - (PerRow - 1) * 0.5f) * Radius * 0.24f;
		const float Z = HalfHeight * (0.55f - Row * 0.35f);
		PlaceholderBooks.Add(AddPiece(Cube, FVector(Radius * 0.95f, Y, Z), FVector(0.14f, Radius * 0.0022f, HalfHeight * 0.0028f),
			BookColors[Index % UE_ARRAY_COUNT(BookColors)]));
	}
}

void ADreamArmatoste::ReceiveDreamHit(float Damage, float PoiseDamage, FVector Direction, float KnockbackForce, AActor* HitInstigator)
{
	// Con los ojos al aire se desestabiliza mucho más.
	const float Exposure = GetEyeExposure();
	PoiseDamage *= 1.f + MaxEyePoiseBonus * Exposure;
	KnockbackResistance = BaseKnockbackResistance * FMath::Lerp(1.f, ExposedKnockbackResistanceScale, Exposure);
	Super::ReceiveDreamHit(Damage, PoiseDamage, Direction, KnockbackForce, HitInstigator);
}

void ADreamArmatoste::ResetEnemy()
{
	Super::ResetEnemy();
	BooksLeft = TotalBooks;
	NextHand = 0;
	KnockbackResistance = BaseKnockbackResistance;
	RefreshBookVisuals();
}

#undef LOCTEXT_NAMESPACE
