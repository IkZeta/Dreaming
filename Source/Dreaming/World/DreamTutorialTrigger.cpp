#include "World/DreamTutorialTrigger.h"

#include "Core/DreamAssets.h"
#include "Characters/DreamPlayerCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "UI/DreamHUD.h"
#include "UObject/ConstructorHelpers.h"

ADreamTutorialTrigger::ADreamTutorialTrigger()
{
	PrimaryActorTick.bCanEverTick = false;

	TriggerArea = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerArea"));
	TriggerArea->SetBoxExtent(FVector(150.f, 600.f, 200.f));
	TriggerArea->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = TriggerArea;

	CatSpot = CreateDefaultSubobject<USceneComponent>(TEXT("CatSpot"));
	CatSpot->SetupAttachment(TriggerArea);
	CatSpot->SetRelativeLocation(FVector(250.f, 350.f, -190.f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));

	auto MakePart = [this](const TCHAR* PartName, UStaticMesh* PartMesh, const FVector& Location, const FVector& Scale)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(PartName);
		Part->SetupAttachment(CatSpot);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetRelativeLocation(Location);
		Part->SetRelativeScale3D(Scale);
		if (PartMesh)
		{
			Part->SetStaticMesh(PartMesh);
		}
		return Part;
	};

	// Gato provisional hecho de formas básicas: cuerpo, cabeza y orejas.
	CatBody = MakePart(TEXT("CatBody"), CubeMesh.Object, FVector(0.f, 0.f, 20.f), FVector(0.5f, 0.25f, 0.3f));
	CatHead = MakePart(TEXT("CatHead"), SphereMesh.Object, FVector(30.f, 0.f, 50.f), FVector(0.3f));
	CatEarLeft = MakePart(TEXT("CatEarLeft"), ConeMesh.Object, FVector(30.f, -9.f, 70.f), FVector(0.08f, 0.08f, 0.12f));
	CatEarRight = MakePart(TEXT("CatEarRight"), ConeMesh.Object, FVector(30.f, 9.f, 70.f), FVector(0.08f, 0.08f, 0.12f));
}

void ADreamTutorialTrigger::BeginPlay()
{
	Super::BeginPlay();

	TriggerArea->OnComponentBeginOverlap.AddDynamic(this, &ADreamTutorialTrigger::HandleOverlap);

	// Si está el modelo del gato misterioso, sustituye a las formas provisionales.
	if (DreamAssets::SpawnCatModel(CatSpot))
	{
		for (UStaticMeshComponent* Part : { CatBody.Get(), CatHead.Get(), CatEarLeft.Get(), CatEarRight.Get() })
		{
			Part->DestroyComponent();
		}
		CatBody = nullptr;
		CatHead = nullptr;
		CatEarLeft = nullptr;
		CatEarRight = nullptr;
	}
	else
	{
		for (UStaticMeshComponent* Part : { CatBody.Get(), CatHead.Get(), CatEarLeft.Get(), CatEarRight.Get() })
		{
			if (UMaterialInstanceDynamic* MID = Part->CreateAndSetMaterialInstanceDynamic(0))
			{
				MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.12f, 0.08f, 0.2f));
			}
		}
	}
	SetCatVisible(false);
}

void ADreamTutorialTrigger::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ADreamPlayerCharacter* Player = Cast<ADreamPlayerCharacter>(OtherActor);
	if (bTriggered || !Player)
	{
		return;
	}
	bTriggered = true;

	if (const APlayerController* PC = Cast<APlayerController>(Player->GetController()))
	{
		if (ADreamHUD* HUD = PC->GetHUD<ADreamHUD>())
		{
			HUD->ShowCatLine(Line, Duration);
		}
	}

	if (bShowCat)
	{
		// El gato aparece mirando a Kroker... y desaparece cuando termina de hablar.
		const FVector ToPlayer = Player->GetActorLocation() - CatSpot->GetComponentLocation();
		CatSpot->SetWorldRotation(FRotator(0.f, ToPlayer.Rotation().Yaw, 0.f));
		SetCatVisible(true);
		OnCatAppeared();
		GetWorldTimerManager().SetTimer(HideCatTimer, this, &ADreamTutorialTrigger::HideCat, Duration, false);
	}
}

void ADreamTutorialTrigger::SetCatVisible(bool bVisible)
{
	CatSpot->SetVisibility(bVisible, true);
}

void ADreamTutorialTrigger::HideCat()
{
	SetCatVisible(false);
}
