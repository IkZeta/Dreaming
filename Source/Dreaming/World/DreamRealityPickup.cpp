#include "World/DreamRealityPickup.h"

#include "Core/DreamAssets.h"
#include "Characters/DreamPlayerCharacter.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Save/DreamSaveSubsystem.h"
#include "UObject/ConstructorHelpers.h"

ADreamRealityPickup::ADreamRealityPickup()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 1.f / 30.f;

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

	// Turquesa y rosa como los triangulitos de la realidad fragmentada.
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(PickupArea);
	Glow->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
	Glow->SetLightColor(FLinearColor(0.55f, 0.85f, 1.f));
	Glow->SetAttenuationRadius(350.f);
	Glow->SetCastShadows(false);
	Glow->SetIntensity(GlowIntensity);
}

void ADreamRealityPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Time = GetWorld()->GetTimeSeconds();
	const float Pulse = 0.5f + 0.5f * FMath::Sin(Time * PulseRate * UE_TWO_PI);
	Glow->SetIntensity(GlowIntensity * FMath::Lerp(0.45f, 1.f, Pulse));
	Glow->SetLightColor(FMath::Lerp(FLinearColor(0.55f, 0.85f, 1.f), FLinearColor(1.f, 0.55f, 0.85f), Pulse));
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
	else if (UMaterialInstanceDynamic* MID = DreamAssets::CreatePlaceholderMID(Visual))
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
	UDreamSaveSubsystem::RequestAutosave(Player);
	Destroy();
}
