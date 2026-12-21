#include "World/DreamNightLight.h"

#include "Core/DreamAssets.h"
#include "Characters/DreamPlayerCharacter.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Save/DreamSaveSubsystem.h"
#include "Materials/Material.h"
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

	// Gato provisional (formas básicas), sentado al lado de la lucecita. Oculto hasta descansar.
	CatSpot = CreateDefaultSubobject<USceneComponent>(TEXT("CatSpot"));
	CatSpot->SetupAttachment(InteractionArea);
	CatSpot->SetRelativeLocation(FVector(60.f, 90.f, 0.f));
	CatSpot->SetRelativeRotation(FRotator(0.f, -60.f, 0.f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CatCube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CatCone(TEXT("/Engine/BasicShapes/Cone.Cone"));
	auto MakeCatPart = [this](const TCHAR* PartName, UStaticMesh* PartMesh, const FVector& Location, const FVector& Scale)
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
	CatBody = MakeCatPart(TEXT("CatBody"), CatCube.Object, FVector(0.f, 0.f, 20.f), FVector(0.5f, 0.25f, 0.3f));
	CatHead = MakeCatPart(TEXT("CatHead"), SphereMesh.Object, FVector(30.f, 0.f, 50.f), FVector(0.3f));
	CatEarLeft = MakeCatPart(TEXT("CatEarLeft"), CatCone.Object, FVector(30.f, -9.f, 70.f), FVector(0.08f, 0.08f, 0.12f));
	CatEarRight = MakeCatPart(TEXT("CatEarRight"), CatCone.Object, FVector(30.f, 9.f, 70.f), FVector(0.08f, 0.08f, 0.12f));

	RespawnPoint = CreateDefaultSubobject<USceneComponent>(TEXT("RespawnPoint"));
	RespawnPoint->SetupAttachment(InteractionArea);
	RespawnPoint->SetRelativeLocation(FVector(120.f, 0.f, 0.f));
}

void ADreamNightLight::BeginPlay()
{
	Super::BeginPlay();

	// Modelo de la lucecita de pared: pegado a la pared que queda detrás (el -X del actor).
	if (UStaticMesh* Model = DreamAssets::LoadStatic(DreamAssets::NightLightWall))
	{
		PlugMesh->SetStaticMesh(Model);
		PlugMesh->SetRelativeLocationAndRotation(FVector(-45.f, 0.f, 35.f), FRotator(0.f, -90.f, 0.f));
		PlugMesh->SetRelativeScale3D(FVector::OneVector);
		bUsingModel = true;
	}
	UpdateGlow();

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
			if (UMaterialInstanceDynamic* MID = DreamAssets::CreatePlaceholderMID(Part))
			{
				MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.12f, 0.08f, 0.2f));
			}
		}
	}
	SetCatPresent(false);
}

void ADreamNightLight::SetCatPresent(bool bPresent)
{
	CatSpot->SetVisibility(bPresent, true);
	OnCatPresenceChanged(bPresent);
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
	UDreamSaveSubsystem::RequestAutosave(this);
}

FName ADreamNightLight::GetLightId() const
{
	if (!LightId.IsNone())
	{
		return LightId;
	}
	// Por posición (redondeada a 10 cm): vale igual para las colocadas en el mapa y para las creadas por código.
	const FVector L = GetActorLocation();
	return FName(*FString::Printf(TEXT("NL_%d_%d_%d"),
		FMath::RoundToInt(L.X / 10.f), FMath::RoundToInt(L.Y / 10.f), FMath::RoundToInt(L.Z / 10.f)));
}

FText ADreamNightLight::GetDisplayName() const
{
	return LightName.IsEmpty() ? LOCTEXT("DefaultName", "Night light") : LightName;
}

TArray<ADreamNightLight*> ADreamNightLight::GetLitNightLights(const UObject* WorldContextObject)
{
	TArray<ADreamNightLight*> Result;
	UWorld* World = (GEngine && WorldContextObject)
		? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull)
		: nullptr;
	if (!World)
	{
		return Result;
	}
	for (TActorIterator<ADreamNightLight> It(World); It; ++It)
	{
		if (It->bLit)
		{
			Result.Add(*It);
		}
	}
	Result.Sort([](const ADreamNightLight& A, const ADreamNightLight& B)
	{
		return A.GetDisplayName().CompareTo(B.GetDisplayName()) < 0;
	});
	return Result;
}

void ADreamNightLight::UpdateGlow()
{
	Glow->SetIntensity(bLit ? LitIntensity : UnlitIntensity);

	if (bUsingModel)
	{
		// Lucecita de Tripo: la luna lleva el material *_Glow (importar_tripo.py), cuyo parámetro "Glow" es el brillo.
		for (int32 Index = 0; Index < PlugMesh->GetNumMaterials(); ++Index)
		{
			// Por el material base: tras la primera vez, la ranura ya tiene un MID con otro nombre.
			const UMaterialInterface* Current = PlugMesh->GetMaterial(Index);
			const UMaterial* Base = Current ? Current->GetMaterial() : nullptr;
			if (Base && Base->GetName().EndsWith(TEXT("_Glow")))
			{
				UMaterialInstanceDynamic* GlowMID = Cast<UMaterialInstanceDynamic>(PlugMesh->GetMaterial(Index));
				if (!GlowMID)
				{
					GlowMID = PlugMesh->CreateDynamicMaterialInstance(Index);
				}
				if (GlowMID)
				{
					GlowMID->SetScalarParameterValue(TEXT("Glow"), bLit ? 4.f : 0.6f);
				}
			}
		}
	}
	else if (UMaterialInstanceDynamic* MID = PlugMesh->CreateAndSetMaterialInstanceDynamic(0))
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
	Player->SitAtNightLight(this);
}

FText ADreamNightLight::GetInteractionPrompt_Implementation() const
{
	return bLit
		? LOCTEXT("UseLight", "Sit by the night light")
		: LOCTEXT("LightUp", "Switch on the night light");
}

#undef LOCTEXT_NAMESPACE
