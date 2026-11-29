#include "World/DreamNightLight.h"

#include "Characters/DreamPlayerCharacter.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "DreamNightLight"

ADreamNightLight::ADreamNightLight()
{
	PrimaryActorTick.bCanEverTick = false;

	InteractionArea = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionArea"));
	InteractionArea->InitSphereRadius(150.f);
	InteractionArea->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = InteractionArea;

	PlugMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlugMesh"));
	PlugMesh->SetupAttachment(InteractionArea);
	PlugMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Forma provisional (una bolita sobre el "enchufe") hasta que haya modelo.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		PlugMesh->SetStaticMesh(SphereMesh.Object);
		PlugMesh->SetRelativeLocation(FVector(0.f, 0.f, 30.f));
		PlugMesh->SetRelativeScale3D(FVector(0.3f));
	}

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(PlugMesh);
	Glow->SetLightColor(FLinearColor(1.f, 0.78f, 0.45f)); // luz cálida de lucecita
	Glow->SetAttenuationRadius(600.f);
	Glow->SetCastShadows(false);

	RespawnPoint = CreateDefaultSubobject<USceneComponent>(TEXT("RespawnPoint"));
	RespawnPoint->SetupAttachment(InteractionArea);
	RespawnPoint->SetRelativeLocation(FVector(120.f, 0.f, 0.f));
}

void ADreamNightLight::BeginPlay()
{
	Super::BeginPlay();
	UpdateGlow();
}

void ADreamNightLight::Light()
{
	if (bLit)
	{
		return;
	}
	bLit = true;
	UpdateGlow();
	OnLit();
}

void ADreamNightLight::UpdateGlow()
{
	Glow->SetIntensity(bLit ? LitIntensity : UnlitIntensity);

	if (UMaterialInstanceDynamic* MID = PlugMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), bLit ? FLinearColor(1.f, 0.8f, 0.4f) : FLinearColor(0.3f, 0.25f, 0.2f));
	}
}

FTransform ADreamNightLight::GetRespawnTransform() const
{
	return RespawnPoint->GetComponentTransform();
}

void ADreamNightLight::Interact_Implementation(ADreamPlayerCharacter* Player)
{
	if (!Player)
	{
		return;
	}
	Light();
	Player->RestAt(this);
}

FText ADreamNightLight::GetInteractionPrompt_Implementation() const
{
	return bLit
		? LOCTEXT("Rest", "Rest")
		: LOCTEXT("LightUp", "Switch on the night light");
}

#undef LOCTEXT_NAMESPACE
