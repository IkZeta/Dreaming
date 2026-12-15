#include "World/DreamItemPickup.h"

#include "Core/DreamAssets.h"
#include "Characters/DreamPlayerCharacter.h"
#include "Combat/DreamPajamaData.h"
#include "Combat/DreamBuildComponent.h"
#include "Combat/DreamStickerData.h"
#include "Combat/DreamWeaponData.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "DreamItemPickup"

ADreamItemPickup::ADreamItemPickup()
{
	PrimaryActorTick.bCanEverTick = true;

	InteractionArea = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionArea"));
	InteractionArea->InitSphereRadius(120.f);
	InteractionArea->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = InteractionArea;

	Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual"));
	Visual->SetupAttachment(InteractionArea);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visual->SetRelativeLocation(FVector(0.f, 0.f, 40.f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Visual->SetStaticMesh(CubeMesh.Object);
		Visual->SetRelativeScale3D(FVector(0.35f));
	}
}

void ADreamItemPickup::BeginPlay()
{
	Super::BeginPlay();

	// El arma se ve con su propia forma; el pijama, como un paquetito doblado.
	if (Weapon && Weapon->Mesh)
	{
		Visual->SetStaticMesh(Weapon->Mesh);
		Visual->SetRelativeScale3D(Weapon->MeshScale);
	}
	else if (Pajama)
	{
		Visual->SetRelativeScale3D(FVector(0.45f, 0.35f, 0.12f));
	}

	UMaterialInstanceDynamic* MID = (Weapon && Weapon->Mesh) ? nullptr : DreamAssets::CreatePlaceholderMID(Visual);
	if (MID)
	{
		MID->SetVectorParameterValue(TEXT("Color"), Pajama && !Weapon ? Pajama->PlaceholderTint : FLinearColor(1.f, 0.85f, 0.45f));
	}
	VisualBaseLocation = Visual->GetRelativeLocation();
}

void ADreamItemPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Flota y gira un poco para llamar la atención.
	BobTime += DeltaSeconds;
	Visual->SetRelativeLocation(VisualBaseLocation + FVector(0.f, 0.f, FMath::Sin(BobTime * 2.f) * 8.f));
	Visual->AddLocalRotation(FRotator(0.f, 60.f * DeltaSeconds, 0.f));
}

void ADreamItemPickup::Interact_Implementation(ADreamPlayerCharacter* Player)
{
	if (!Player)
	{
		return;
	}

	if (Weapon)
	{
		Player->WeaponSlots.AddUnique(Weapon);
		Player->EquipWeapon(Weapon);
	}
	if (Pajama)
	{
		Player->EquipPajama(Pajama);
	}
	if (Player->Build)
	{
		if (Sticker)
		{
			Player->Build->AddSticker(Sticker);
		}
		if (Crayon != EDreamInfusion::Standard)
		{
			Player->Build->UnlockInfusion(Crayon);
		}
	}

	OnPickedUp(Player);
	Destroy();
}

FText ADreamItemPickup::GetInteractionPrompt_Implementation() const
{
	const FText ItemName = Weapon ? Weapon->DisplayName : (Pajama ? Pajama->DisplayName
		: (Sticker ? Sticker->DisplayName : (Crayon != EDreamInfusion::Standard ? DreamBuild::GetInfusionDisplayName(Crayon) : FText::GetEmpty())));
	return FText::Format(LOCTEXT("PickUpFmt", "Pick up {0}"), ItemName);
}

#undef LOCTEXT_NAMESPACE
