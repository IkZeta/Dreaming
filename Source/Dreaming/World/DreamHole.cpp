#include "World/DreamHole.h"

#include "Characters/DreamCharacterBase.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/DreamAssets.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Save/DreamSaveSubsystem.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ADreamHole::ADreamHole()
{
	PrimaryActorTick.bCanEverTick = true;

	HoleArea = CreateDefaultSubobject<UBoxComponent>(TEXT("HoleArea"));
	HoleArea->SetBoxExtent(FVector(200.f, 200.f, 100.f));
	HoleArea->SetCollisionProfileName(TEXT("Trigger"));
	HoleArea->SetGenerateOverlapEvents(true);
	RootComponent = HoleArea;

	HoleVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HoleVisual"));
	HoleVisual->SetupAttachment(HoleArea);
	HoleVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Tapa: es solo visual (el suelo de debajo es el que se pisa). Cubo aplanado hasta que esté SM_DreamHole_Lid.
	LidVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LidVisual"));
	LidVisual->SetupAttachment(HoleArea);
	LidVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LidVisual->SetCastShadow(false);
	LidVisual->SetHiddenInGame(true);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		LidVisual->SetStaticMesh(CubeMesh.Object);
	}
}

FName ADreamHole::GetSealedFlag() const
{
	return PersistentId.IsNone() ? NAME_None : FName(*FString::Printf(TEXT("Hole.%s.Sealed"), *PersistentId.ToString()));
}

bool ADreamHole::CanEverClose() const
{
	return !bStartsOpen || AutoCloseAfter > 0.f || (CycleOpenSeconds > 0.f && CycleClosedSeconds > 0.f) || !PersistentId.IsNone();
}

void ADreamHole::BeginPlay()
{
	Super::BeginPlay();

	SetupLid();

	const FName SealedFlag = GetSealedFlag();
	if (!SealedFlag.IsNone() && UDreamSaveSubsystem::HasWorldFlag(this, SealedFlag))
	{
		bSealed = true;
	}

	if (bStartsOpen && !bSealed)
	{
		Open();
	}
	else
	{
		Close();
	}

	if (!bSealed && CycleOpenSeconds > 0.f && CycleClosedSeconds > 0.f)
	{
		GetWorldTimerManager().SetTimer(CycleTimer, this, &ADreamHole::CycleStep, bIsOpen ? CycleOpenSeconds : CycleClosedSeconds, false);
	}
	bReady = true;
}

void ADreamHole::SetupLid()
{
	if (!bShowLidWhenClosed || !CanEverClose())
	{
		LidVisual->SetHiddenInGame(true);
		return;
	}

	const FVector Extent = HoleArea->GetScaledBoxExtent();
	const FVector Center = HoleArea->GetComponentLocation();

	if (UStaticMesh* Model = DreamAssets::LoadStatic(DreamAssets::DreamHoleLid))
	{
		// El modelo cabe en la caja de 4 x 4 m (extensión 200).
		LidVisual->SetStaticMesh(Model);
		LidVisual->SetWorldScale3D(FVector(Extent.X / 200.f, Extent.Y / 200.f, 1.f));
	}
	else
	{
		// Cubo de 1 m aplanado a 4 cm, morado oscuro como la costura del sueño.
		LidVisual->SetWorldScale3D(FVector(Extent.X / 50.f, Extent.Y / 50.f, 0.04f));
		if (UMaterialInstanceDynamic* MID = DreamAssets::CreatePlaceholderMID(LidVisual))
		{
			MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.18f, 0.1f, 0.3f));
		}
	}

	float LidZ = Center.Z + Extent.Z - 50.f;
	if (LidRelativeZ >= 0.f)
	{
		LidZ = GetActorLocation().Z + LidRelativeZ;
	}
	else
	{
		// Busca el suelo bajo el centro (solo geometría estática, sin personajes).
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(DreamHoleLid), false, this);
		const FVector Start(Center.X, Center.Y, Center.Z + Extent.Z);
		const FVector End(Center.X, Center.Y, Center.Z - Extent.Z);
		if (GetWorld()->LineTraceSingleByObjectType(Hit, Start, End, FCollisionObjectQueryParams(ECC_WorldStatic), Params))
		{
			LidZ = Hit.ImpactPoint.Z + 1.f;
		}
	}
	LidVisual->SetWorldLocation(FVector(Center.X, Center.Y, LidZ));
	LidVisual->SetWorldRotation(FRotator(0.f, GetActorRotation().Yaw, 0.f));
	LidBaseLocation = LidVisual->GetRelativeLocation();
}

void ADreamHole::CycleStep()
{
	if (bSealed)
	{
		return;
	}
	if (bIsOpen || bOpeningWarning)
	{
		Close();
		GetWorldTimerManager().SetTimer(CycleTimer, this, &ADreamHole::CycleStep, CycleClosedSeconds, false);
	}
	else
	{
		Open();
		// El tiempo de aviso no cuenta como tiempo abierto.
		GetWorldTimerManager().SetTimer(CycleTimer, this, &ADreamHole::CycleStep, CycleOpenSeconds + (bOpeningWarning ? OpenWarningSeconds : 0.f), false);
	}
}

void ADreamHole::Open()
{
	if (bSealed || bIsOpen || bOpeningWarning)
	{
		return;
	}

	// En plena partida avisa antes de abrirse; al empezar el nivel se abre sin más.
	if (bReady && OpenWarningSeconds > 0.f)
	{
		bOpeningWarning = true;
		WarningElapsed = 0.f;
		SetActorTickEnabled(true);
		GetWorldTimerManager().SetTimer(WarningTimer, this, &ADreamHole::FinishOpen, OpenWarningSeconds, false);
		OnOpenWarning();
		return;
	}
	FinishOpen();
}

void ADreamHole::FinishOpen()
{
	bOpeningWarning = false;
	GetWorldTimerManager().ClearTimer(WarningTimer);

	bIsOpen = true;
	HoleVisual->SetVisibility(true);
	LidVisual->SetHiddenInGame(true);
	LidVisual->SetRelativeLocation(LidBaseLocation);
	SetActorTickEnabled(true);
	OnOpenStateChanged(true);

	if (AutoCloseAfter > 0.f)
	{
		GetWorldTimerManager().SetTimer(AutoCloseTimer, this, &ADreamHole::Close, AutoCloseAfter, false);
	}
}

void ADreamHole::Close()
{
	bIsOpen = false;
	bOpeningWarning = false;
	HoleVisual->SetVisibility(false);
	SetActorTickEnabled(false);
	GetWorldTimerManager().ClearTimer(AutoCloseTimer);
	GetWorldTimerManager().ClearTimer(WarningTimer);

	const bool bShowLid = bShowLidWhenClosed && CanEverClose();
	LidVisual->SetHiddenInGame(!bShowLid);
	LidVisual->SetRelativeLocationAndRotation(LidBaseLocation, FRotator::ZeroRotator);
	OnOpenStateChanged(false);
}

void ADreamHole::Seal()
{
	bSealed = true;
	GetWorldTimerManager().ClearTimer(CycleTimer);
	Close();

	const FName SealedFlag = GetSealedFlag();
	if (!SealedFlag.IsNone())
	{
		UDreamSaveSubsystem::SetWorldFlag(this, SealedFlag);
	}
}

void ADreamHole::ApplySavedState()
{
	const FName SealedFlag = GetSealedFlag();
	if (!bSealed && !SealedFlag.IsNone() && UDreamSaveSubsystem::HasWorldFlag(this, SealedFlag))
	{
		bSealed = true;
		GetWorldTimerManager().ClearTimer(CycleTimer);
		Close();
	}
}

bool ADreamHole::IsInsideHole(const FVector& WorldLocation) const
{
	// Solo cuenta si el centro del personaje está sobre el agujero (no basta con rozar el borde).
	const FVector Local = HoleArea->GetComponentTransform().InverseTransformPosition(WorldLocation);
	const FVector Extent = HoleArea->GetUnscaledBoxExtent();
	return FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y;
}

void ADreamHole::UpdateLid(float DeltaSeconds)
{
	// La tapa tiembla cada vez más fuerte mientras avisa.
	WarningElapsed += DeltaSeconds;
	const float Alpha = OpenWarningSeconds > 0.f ? FMath::Clamp(WarningElapsed / OpenWarningSeconds, 0.f, 1.f) : 1.f;
	const float Shake = FMath::Lerp(0.5f, 3.f, Alpha);
	LidVisual->SetRelativeLocationAndRotation(
		LidBaseLocation + FVector(0.f, 0.f, FMath::FRandRange(0.f, 2.f * Shake)),
		FRotator(FMath::FRandRange(-Shake, Shake), 0.f, FMath::FRandRange(-Shake, Shake)));
}

void ADreamHole::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bOpeningWarning)
	{
		UpdateLid(DeltaSeconds);
		return;
	}

	if (!bIsOpen)
	{
		return;
	}

	TArray<AActor*> Overlapping;
	HoleArea->GetOverlappingActors(Overlapping, ADreamCharacterBase::StaticClass());

	for (AActor* Actor : Overlapping)
	{
		ADreamCharacterBase* Character = Cast<ADreamCharacterBase>(Actor);
		if (!Character || Character->IsDead() || Character->IsFallingIntoHole() || Character->bImmuneToHoles)
		{
			continue;
		}
		if (!bAffectsPlayer && Character->IsPlayerControlled())
		{
			continue;
		}
		if (IsInsideHole(Character->GetActorLocation()))
		{
			Character->FallIntoHole(this, FallDuration);
			OnSwallowed.Broadcast(this, Character);
		}
	}
}

bool ADreamHole::IsFootOverHole(const FVector& FootLocation) const
{
	// Mientras avisa también cuenta: la IA se aparta antes de que se abra.
	if (!bIsOpen && !bOpeningWarning)
	{
		return false;
	}
	const FVector Local = HoleArea->GetComponentTransform().InverseTransformPosition(FootLocation);
	const FVector Extent = HoleArea->GetUnscaledBoxExtent();
	return FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z + 50.f;
}
