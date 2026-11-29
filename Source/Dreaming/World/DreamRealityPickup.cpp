#include "World/DreamRealityPickup.h"

#include "Core/DreamAssets.h"
#include "Characters/DreamPlayerCharacter.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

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

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		Visual->SetStaticMesh(SphereMesh.Object);
		Visual->SetRelativeLocation(FVector(0.f, 0.f, 40.f));
		Visual->SetRelativeScale3D(FVector(0.4f));
	}
}

void ADreamRealityPickup::BeginPlay()
{
	Super::BeginPlay();
	PickupArea->OnComponentBeginOverlap.AddDynamic(this, &ADreamRealityPickup::HandleOverlap);

	// La mancha de realidad importada; si no está, la bolita morada provisional.
	if (UStaticMesh* Model = DreamAssets::LoadStatic(DreamAssets::RealityStain))
	{
		Visual->SetStaticMesh(Model);
		Visual->SetRelativeLocation(FVector(0.f, 0.f, 2.f));
		Visual->SetRelativeScale3D(FVector::OneVector);
	}
	else if (UMaterialInstanceDynamic* MID = Visual->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.7f, 0.4f, 1.f));
	}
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
