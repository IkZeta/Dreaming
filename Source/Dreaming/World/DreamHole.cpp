#include "World/DreamHole.h"

#include "Characters/DreamCharacterBase.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "TimerManager.h"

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
}

void ADreamHole::BeginPlay()
{
	Super::BeginPlay();

	if (bStartsOpen)
	{
		Open();
	}
	else
	{
		Close();
	}

	if (CycleOpenSeconds > 0.f && CycleClosedSeconds > 0.f)
	{
		GetWorldTimerManager().SetTimer(CycleTimer, this, &ADreamHole::CycleStep, bIsOpen ? CycleOpenSeconds : CycleClosedSeconds, false);
	}
}

void ADreamHole::CycleStep()
{
	if (bIsOpen)
	{
		Close();
	}
	else
	{
		Open();
	}
	GetWorldTimerManager().SetTimer(CycleTimer, this, &ADreamHole::CycleStep, bIsOpen ? CycleOpenSeconds : CycleClosedSeconds, false);
}

void ADreamHole::Open()
{
	bIsOpen = true;
	HoleVisual->SetVisibility(true);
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
	HoleVisual->SetVisibility(false);
	SetActorTickEnabled(false);
	GetWorldTimerManager().ClearTimer(AutoCloseTimer);
	OnOpenStateChanged(false);
}

bool ADreamHole::IsInsideHole(const FVector& WorldLocation) const
{
	// Solo cuenta si el centro del personaje está sobre el agujero (no basta con rozar el borde).
	const FVector Local = HoleArea->GetComponentTransform().InverseTransformPosition(WorldLocation);
	const FVector Extent = HoleArea->GetUnscaledBoxExtent();
	return FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y;
}

void ADreamHole::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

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
	if (!bIsOpen)
	{
		return false;
	}
	const FVector Local = HoleArea->GetComponentTransform().InverseTransformPosition(FootLocation);
	const FVector Extent = HoleArea->GetUnscaledBoxExtent();
	return FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z + 50.f;
}
