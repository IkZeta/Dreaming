#include "World/DreamNightLight.h"

#include "Characters/DreamPlayerCharacter.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"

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
