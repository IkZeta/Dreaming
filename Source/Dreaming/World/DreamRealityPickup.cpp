#include "World/DreamRealityPickup.h"

#include "Characters/DreamPlayerCharacter.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"

ADreamRealityPickup::ADreamRealityPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	PickupArea = CreateDefaultSubobject<USphereComponent>(TEXT("PickupArea"));
	PickupArea->InitSphereRadius(90.f);
	PickupArea->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = PickupArea;

	Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual"));
	Visual->SetupAttachment(PickupArea);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ADreamRealityPickup::BeginPlay()
{
	Super::BeginPlay();
	PickupArea->OnComponentBeginOverlap.AddDynamic(this, &ADreamRealityPickup::HandleOverlap);
}

void ADreamRealityPickup::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ADreamPlayerCharacter* Player = Cast<ADreamPlayerCharacter>(OtherActor);
	if (!Player || Player->IsDead())
	{
		return;
	}
	Player->AddReality(Amount);
	Player->ClearDroppedReality(this);
	OnCollected();
	Destroy();
}
