#include "Core/DreamTestArenaGameMode.h"

#include "Characters/DreamEnemyCharacter.h"
#include "Characters/DreamPlayerCharacter.h"
#include "Combat/DreamAttributeComponent.h"
#include "Combat/DreamBuildComponent.h"
#include "Combat/DreamCatalog.h"
#include "Combat/DreamStickerData.h"
#include "Combat/DreamPajamaData.h"
#include "Combat/DreamProjectile.h"
#include "Combat/DreamWeaponData.h"
#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/Engine.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Core/DreamAssets.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "World/DreamHole.h"
#include "World/DreamItemPickup.h"
#include "World/DreamNightLight.h"

#define LOCTEXT_NAMESPACE "DreamTestArena"

namespace Arena
{
	constexpr float Tile = 400.f;		// tamaño de cada baldosa del suelo
	constexpr int32 HalfTiles = 6;		// 12 x 12 baldosas = 4800 x 4800

	const FLinearColor FloorA(0.45f, 0.42f, 0.6f);
	const FLinearColor FloorB(0.55f, 0.5f, 0.7f);
	const FLinearColor BridgeColor(0.6f, 0.45f, 0.35f);
	const FLinearColor VoidColor(0.f, 0.f, 0.f);

	/** Baldosas que NO existen (agujeros). i = eje X, j = eje Y, de -6 a 5. */
	bool IsGap(int32 I, int32 J)
	{
		// Puente al este: solo quedan las dos filas centrales.
		if (I >= 1 && J != -1 && J != 0)
		{
			return true;
		}
		// Agujero fijo en una esquina de la zona de inicio.
		if (I == -5 && (J == 3 || J == 4))
		{
			return true;
		}
		return false;
	}

	FVector TileCenter(int32 I, int32 J)
	{
		return FVector((I + 0.5f) * Tile, (J + 0.5f) * Tile, 0.f);
	}
}

ADreamTestArenaGameMode::ADreamTestArenaGameMode()
{
}

void ADreamTestArenaGameMode::BeginPlay()
{
	Super::BeginPlay();
	EnsureArenaBuilt();
}

AActor* ADreamTestArenaGameMode::FindPlayerStart_Implementation(AController* Player, const FString& IncomingName)
{
	EnsureArenaBuilt();
	return ArenaPlayerStart ? ArenaPlayerStart.Get() : Super::FindPlayerStart_Implementation(Player, IncomingName);
}

void ADreamTestArenaGameMode::SetPlayerDefaults(APawn* PlayerPawn)
{
	Super::SetPlayerDefaults(PlayerPawn);

	ADreamPlayerCharacter* Player = Cast<ADreamPlayerCharacter>(PlayerPawn);
	if (!Player)
	{
		return;
	}

	CreateTestWeapons();
	if (Player->WeaponSlots.Num() == 0)
	{
		Player->WeaponSlots = TestWeapons;
		Player->EquipWeapon(TestWeapons[0]);
	}
	if (Player->GetReality() == 0)
	{
		Player->AddReality(StartingReality);
	}
	// En la arena de pruebas se empieza con las gotas para los ojos.
	Player->GrantEyeDrops();
	// Y con todas las pegatinas y ceras para probar builds (dos pegatinas puestas).
	CreateBuildCatalog();
	if (UDreamBuildComponent* Build = Player->Build)
	{
		for (UDreamStickerData* Sticker : CatalogStickers)
		{
			Build->AddSticker(Sticker);
		}
		for (int32 Index = 1; Index < static_cast<int32>(EDreamInfusion::MAX); ++Index)
		{
			Build->UnlockInfusion(static_cast<EDreamInfusion>(Index));
		}
		if (CatalogStickers.Num() >= 3)
		{
			Build->EquipSticker(CatalogStickers[0], 0);	// estrella dorada
			Build->EquipSticker(CatalogStickers[2], 1);	// elefante
		}
	}
	// El primer pijama de Kroker, el que encuentra en el desván.
	if (!Player->GetEquippedPajama())
	{
		Player->EquipPajama(GetStarterPajama());
	}
}

void ADreamTestArenaGameMode::EnsureArenaBuilt()
{
	if (bArenaBuilt || !GetWorld())
	{
		return;
	}
	bArenaBuilt = true;

	CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	PlaneMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	CylinderMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	ConeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));

	BuildGeometry();
	SpawnGameplayActors();

#if !UE_BUILD_SHIPPING
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 8.f, FColor::Cyan, TEXT("Dreaming: arena de pruebas construida"));
	}
#endif
}

bool ADreamTestArenaGameMode::SetupEnemyModel(ADreamEnemyCharacter* Enemy, const TCHAR* ModelPath, float CapsuleRadius, float CapsuleHalfHeight, FTransform& InOutTransform) const
{
	if (!Enemy || !DreamAssets::LoadSkeletal(ModelPath))
	{
		return false;
	}
	Enemy->ModelAsset = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(ModelPath));
	Enemy->ModelCapsuleRadius = CapsuleRadius;
	Enemy->ModelCapsuleHalfHeight = CapsuleHalfHeight;
	InOutTransform.SetScale3D(FVector::OneVector);
	return true;
}

UStaticMeshComponent* ADreamTestArenaGameMode::AddMesh(AActor* TargetActor, UStaticMesh* Mesh, const FVector& Location, const FVector& Scale, const FLinearColor& Color, bool bCollide)
{
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(TargetActor);
	Comp->SetMobility(EComponentMobility::Movable);
	Comp->SetStaticMesh(Mesh);
	Comp->SetupAttachment(TargetActor->GetRootComponent());
	Comp->SetWorldLocation(Location);
	Comp->SetWorldScale3D(Scale);
	if (bCollide)
	{
		Comp->SetCollisionProfileName(TEXT("BlockAll"));
	}
	else
	{
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	Comp->RegisterComponent();

	if (UMaterialInstanceDynamic* MID = DreamAssets::CreatePlaceholderMID(Comp))
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
	}
	return Comp;
}

void ADreamTestArenaGameMode::BuildGeometry()
{
	AActor* Geometry = SpawnGeometryRoot(TEXT("DreamArenaGeometry"));

	// Suelo a baldosas (la cara superior queda en Z = 0). El cubo básico mide 100 uds.
	for (int32 I = -Arena::HalfTiles; I < Arena::HalfTiles; ++I)
	{
		for (int32 J = -Arena::HalfTiles; J < Arena::HalfTiles; ++J)
		{
			if (Arena::IsGap(I, J))
			{
				continue;
			}
			const bool bBridge = I >= 1;
			const FLinearColor Color = bBridge ? Arena::BridgeColor : (((I + J) & 1) ? Arena::FloorA : Arena::FloorB);
			AddMesh(Geometry, CubeMesh, Arena::TileCenter(I, J) - FVector(0.f, 0.f, 25.f), FVector(Arena::Tile / 100.f, Arena::Tile / 100.f, 0.5f), Color, true);
		}
	}

	// Algunos bloques para cubrirse y practicar empujes contra paredes.
	AddMesh(Geometry, CubeMesh, FVector(-1400.f, -1400.f, 100.f), FVector(2.f, 2.f, 2.f), Arena::FloorB, true);
	AddMesh(Geometry, CubeMesh, FVector(-600.f, 1500.f, 100.f), FVector(1.f, 4.f, 2.f), Arena::FloorB, true);

	AddSkyAndFog(Geometry, 8.f, FLinearColor(1.f, 0.85f, 0.95f), FRotator(-35.f, 35.f, 0.f));

	// Luces de relleno lilas para el ambiente onírico.
	AddPointLight(Geometry, FVector(-1600.f, 0.f, 700.f), 8000.f, 2600.f, FLinearColor(0.7f, 0.6f, 1.f));
	AddPointLight(Geometry, FVector(0.f, -1600.f, 700.f), 8000.f, 2600.f, FLinearColor(0.7f, 0.6f, 1.f));
	AddPointLight(Geometry, FVector(0.f, 1600.f, 700.f), 8000.f, 2600.f, FLinearColor(0.7f, 0.6f, 1.f));
	AddPointLight(Geometry, FVector(1600.f, 0.f, 700.f), 8000.f, 2600.f, FLinearColor(0.7f, 0.6f, 1.f));
}

AActor* ADreamTestArenaGameMode::SpawnGeometryRoot(const TCHAR* Name)
{
	FActorSpawnParameters Params;
	Params.Name = MakeUniqueObjectName(GetWorld()->GetCurrentLevel(), AActor::StaticClass(), Name);
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Geometry = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Params);
	USceneComponent* Root = NewObject<USceneComponent>(Geometry, TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	Geometry->SetRootComponent(Root);
	Root->RegisterComponent();
	return Geometry;
}

void ADreamTestArenaGameMode::AddSkyAndFog(AActor* Geometry, float SunIntensity, const FLinearColor& SunColor, const FRotator& SunRotation)
{
	USceneComponent* Root = Geometry->GetRootComponent();

	UDirectionalLightComponent* Sun = NewObject<UDirectionalLightComponent>(Geometry, TEXT("DreamSun"));
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetupAttachment(Root);
	Sun->SetWorldRotation(SunRotation);
	Sun->SetIntensity(SunIntensity);
	Sun->SetLightColor(SunColor);
	Sun->SetAtmosphereSunLight(true);
	Sun->LightSourceAngle = 2.f;			// sombras suaves
	Sun->bEnableLightShaftBloom = true;		// rayos de luz entre la niebla
	Sun->SetVolumetricScatteringIntensity(1.5f);
	Sun->RegisterComponent();

	USkyAtmosphereComponent* Atmosphere = NewObject<USkyAtmosphereComponent>(Geometry, TEXT("DreamAtmosphere"));
	Atmosphere->SetupAttachment(Root);
	Atmosphere->RegisterComponent();

	USkyLightComponent* SkyLight = NewObject<USkyLightComponent>(Geometry, TEXT("DreamSkyLight"));
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->SetupAttachment(Root);
	SkyLight->bRealTimeCapture = true;
	SkyLight->SetIntensity(1.5f);
	SkyLight->RegisterComponent();
	SkyLight->RecaptureSky();

	UExponentialHeightFogComponent* Fog = NewObject<UExponentialHeightFogComponent>(Geometry, TEXT("DreamFog"));
	Fog->SetupAttachment(Root);
	Fog->SetFogDensity(0.02f);
	Fog->SetFogInscatteringColor(FLinearColor(0.45f, 0.4f, 0.7f));
	Fog->SetVolumetricFog(true);				// niebla volumétrica: las luces "flotan" como en un sueño
	Fog->SetVolumetricFogScatteringDistribution(0.4f);
	Fog->RegisterComponent();

	// Postproceso global con aire onírico: bloom suave, viñeta, algo de aberración y tono lila.
	UPostProcessComponent* PostProcess = NewObject<UPostProcessComponent>(Geometry, TEXT("DreamPostProcess"));
	PostProcess->SetupAttachment(Root);
	PostProcess->bUnbound = true;
	FPostProcessSettings& PP = PostProcess->Settings;
	PP.bOverride_BloomIntensity = true;				PP.BloomIntensity = 0.9f;
	PP.bOverride_BloomThreshold = true;				PP.BloomThreshold = 0.8f;
	PP.bOverride_VignetteIntensity = true;			PP.VignetteIntensity = 0.5f;
	PP.bOverride_SceneFringeIntensity = true;		PP.SceneFringeIntensity = 0.6f;
	PP.bOverride_ColorSaturation = true;			PP.ColorSaturation = FVector4(1.05f, 1.f, 1.1f, 1.05f);
	PP.bOverride_ColorGain = true;					PP.ColorGain = FVector4(1.f, 0.97f, 1.05f, 1.f);
	PP.bOverride_ColorContrast = true;				PP.ColorContrast = FVector4(1.05f, 1.05f, 1.05f, 1.05f);
	PP.bOverride_AmbientOcclusionIntensity = true;	PP.AmbientOcclusionIntensity = 0.7f;
	PP.bOverride_MotionBlurAmount = true;			PP.MotionBlurAmount = 0.25f;
	PP.bOverride_FilmGrainIntensity = true;			PP.FilmGrainIntensity = 0.08f;
	PP.bOverride_AutoExposureMinBrightness = true;	PP.AutoExposureMinBrightness = -2.f;
	PP.bOverride_AutoExposureMaxBrightness = true;	PP.AutoExposureMaxBrightness = 10.f;
	PP.bOverride_AutoExposureSpeedUp = true;		PP.AutoExposureSpeedUp = 2.f;
	PP.bOverride_AutoExposureSpeedDown = true;		PP.AutoExposureSpeedDown = 1.f;
	PP.bOverride_LumenFinalGatherQuality = true;	PP.LumenFinalGatherQuality = 2.f;
	PP.bOverride_LumenReflectionQuality = true;		PP.LumenReflectionQuality = 2.f;
	PP.bOverride_LumenSceneLightingQuality = true;	PP.LumenSceneLightingQuality = 2.f;
	PostProcess->RegisterComponent();
}

void ADreamTestArenaGameMode::AddPointLight(AActor* Geometry, const FVector& Location, float Intensity, float Radius, const FLinearColor& Color)
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(Geometry);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetupAttachment(Geometry->GetRootComponent());
	Light->SetWorldLocation(Location);
	Light->SetIntensity(Intensity);
	Light->SetAttenuationRadius(Radius);
	Light->SetLightColor(Color);
	Light->SetCastShadows(true);
	Light->SetSourceRadius(15.f);
	Light->SetVolumetricScatteringIntensity(2.f);
	Light->RegisterComponent();
}

UDreamPajamaData* ADreamTestArenaGameMode::GetStarterPajama()
{
	if (!StarterPajama)
	{
		StarterPajama = NewObject<UDreamPajamaData>(this, TEXT("Pajama_Starter"));
		StarterPajama->DisplayName = LOCTEXT("StarterPajama", "Striped pajamas");
		StarterPajama->Description = LOCTEXT("StarterPajamaDesc", "Kroker's first pajamas. Soft, a bit too big, and smells like home.");
		StarterPajama->DamageReduction = 0.1f;
		StarterPajama->PoiseBonus = 10.f;
		StarterPajama->Weight = 2.5f;
		StarterPajama->PlaceholderTint = FLinearColor(0.55f, 0.7f, 1.f);
	}
	return StarterPajama;
}

ADreamHole* ADreamTestArenaGameMode::SpawnHole(const FVector& Center, const FVector2D& HalfSize, float VisualZOffset, float CycleOpen, float CycleClosed)
{
	const FTransform Transform(Center);
	ADreamHole* Hole = GetWorld()->SpawnActorDeferred<ADreamHole>(ADreamHole::StaticClass(), Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Hole)
	{
		return nullptr;
	}
	Hole->HoleArea->SetBoxExtent(FVector(HalfSize.X, HalfSize.Y, 150.f));
	Hole->CycleOpenSeconds = CycleOpen;
	Hole->CycleClosedSeconds = CycleClosed;

	// Plano negro como "vacío". El plano básico mide 100 x 100.
	Hole->HoleVisual->SetStaticMesh(PlaneMesh);
	Hole->HoleVisual->SetRelativeLocation(FVector(0.f, 0.f, VisualZOffset));
	Hole->HoleVisual->SetRelativeScale3D(FVector(HalfSize.X / 50.f, HalfSize.Y / 50.f, 1.f));

	Hole->FinishSpawning(Transform);

	if (UMaterialInstanceDynamic* MID = Hole->HoleVisual->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), Arena::VoidColor);
	}
	return Hole;
}

void ADreamTestArenaGameMode::SpawnGameplayActors()
{
	UWorld* World = GetWorld();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// Inicio del jugador
	ArenaPlayerStart = World->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), FVector(-2000.f, 0.f, 120.f), FRotator::ZeroRotator, Params);

	// Lucecita de enchufe
	if (ADreamNightLight* Light = World->SpawnActor<ADreamNightLight>(ADreamNightLight::StaticClass(), FVector(-2100.f, 450.f, 0.f), FRotator(0.f, -90.f, 0.f), Params))
	{
		Light->LightName = LOCTEXT("ArenaLight", "Attic");
	}

	// Agujeros donde faltan baldosas: el centro de la caja queda un poco por debajo del suelo.
	// Esquina (2 baldosas en Y)
	SpawnHole(FVector((-5 + 0.5f) * Arena::Tile, 4.f * Arena::Tile, -100.f), FVector2D(Arena::Tile * 0.5f, Arena::Tile), -140.f);
	// Vacío a los dos lados del puente (X de 400 a 2400)
	SpawnHole(FVector(1400.f, 1400.f, -100.f), FVector2D(1000.f, 1000.f), -140.f);
	SpawnHole(FVector(1400.f, -1400.f, -100.f), FVector2D(1000.f, 1000.f), -140.f);
	// Agujero que "respira": se abre 3 s y se cierra 4 s, sobre una baldosa normal.
	SpawnHole(FVector(-200.f, -1000.f, 0.f), FVector2D(200.f, 200.f), 2.f, 3.f, 4.f);
	// Red de seguridad bajo toda la arena (caerse por el borde también es caer al vacío).
	SpawnHole(FVector(0.f, 0.f, -1400.f), FVector2D(8000.f, 8000.f), -400.f);

	// Enemigos normales en la zona de inicio y cerca del agujero que respira
	const FVector EnemySpots[] = { FVector(-900.f, 600.f, 120.f), FVector(-500.f, -700.f, 120.f), FVector(-1700.f, 1500.f, 120.f) };
	for (const FVector& Spot : EnemySpots)
	{
		World->SpawnActor<ADreamEnemyCharacter>(ADreamEnemyCharacter::StaticClass(), Spot, FRotator(0.f, 180.f, 0.f), Params);
	}

	// Enemigo acorazado en mitad del puente: inmune al daño, hay que romperle la postura y tirarlo.
	FTransform ArmoredTransform(FRotator(0.f, 180.f, 0.f), FVector(1600.f, 0.f, 200.f), FVector(1.3f));
	if (ADreamEnemyCharacter* Armored = World->SpawnActorDeferred<ADreamEnemyCharacter>(ADreamEnemyCharacter::StaticClass(), ArmoredTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		SetupEnemyModel(Armored, DreamAssets::Armatoste, 90.f, 158.f, ArmoredTransform);
		Armored->bOnlyDefeatedByHoles = true;
		Armored->RealityReward = 2000;
		Armored->UnarmedDamage = 90.f;
		Armored->AttackRange = 95.f;
		Armored->AggroRange = 1100.f;
		Armored->AttackCooldown = 2.2f;
		Armored->PoiseBrokenKnockbackMultiplier = 2.5f;
		Armored->Attributes->MaxPoise = 140.f;
		Armored->Attributes->PoiseBrokenDuration = 4.f;
		Armored->Attributes->PoiseRegenDelay = 3.f;
		Armored->UnarmedHitDelay = 0.75f;
		Armored->UnarmedRecovery = 1.7f;
		Armored->TurnRate = 200.f;
		Armored->AttackTrackingRate = 100.f;
		Armored->StandoffDistance = 240.f;
		Armored->FinishSpawning(ArmoredTransform);
	}

	// Armero de builds: armas y pijamas del catálogo para recoger.
	SpawnBuildShowcase();
}

void ADreamTestArenaGameMode::CreateBuildCatalog()
{
	if (CatalogWeapons.Num() > 0)
	{
		return;
	}
	FDreamCatalogMeshes Meshes;
	Meshes.Cube = CubeMesh;
	Meshes.Cylinder = CylinderMesh;
	Meshes.Cone = ConeMesh;
	Meshes.Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	TArray<UDreamWeaponData*> Weapons;
	DreamCatalog::CreateExtraWeapons(this, Meshes, Weapons);
	CatalogWeapons.Append(Weapons);

	TArray<UDreamStickerData*> Stickers;
	DreamCatalog::CreateStickers(this, Stickers);
	CatalogStickers.Append(Stickers);

	TArray<UDreamPajamaData*> Pajamas;
	DreamCatalog::CreateExtraPajamas(this, Pajamas);
	CatalogPajamas.Append(Pajamas);
}

void ADreamTestArenaGameMode::SpawnBuildShowcase()
{
	CreateBuildCatalog();
	UWorld* World = GetWorld();

	// Se crean en diferido para que el objeto ya tenga arma o pijama al empezar (y ponga su forma y color).
	auto SpawnPickup = [World](const FVector& Spot, UDreamWeaponData* Weapon, UDreamPajamaData* Pajama)
	{
		const FTransform Transform(Spot);
		if (ADreamItemPickup* Pickup = World->SpawnActorDeferred<ADreamItemPickup>(ADreamItemPickup::StaticClass(), Transform,
			nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Pickup->Weapon = Weapon;
			Pickup->Pajama = Pajama;
			Pickup->FinishSpawning(Transform);
		}
	};

	// Armas en una fila y pijamas en otra, al suroeste del inicio (lejos de los enemigos y los agujeros).
	for (int32 Index = 0; Index < CatalogWeapons.Num(); ++Index)
	{
		SpawnPickup(FVector(-2250.f, -2200.f + Index * 230.f, 60.f), CatalogWeapons[Index], nullptr);
	}
	for (int32 Index = 0; Index < CatalogPajamas.Num(); ++Index)
	{
		SpawnPickup(FVector(-1850.f, -2200.f + Index * 260.f, 60.f), nullptr, CatalogPajamas[Index]);
	}
}

void ADreamTestArenaGameMode::CreateTestWeapons()
{
	if (TestWeapons.Num() > 0)
	{
		return;
	}

	auto Make = [this](const TCHAR* Id, FText Name, EDreamWeaponCategory Category) -> UDreamWeaponData*
	{
		UDreamWeaponData* W = NewObject<UDreamWeaponData>(this, Id);
		W->DisplayName = Name;
		W->WeaponCategory = Category;
		TestWeapons.Add(W);
		return W;
	};

	// Bate: lento, contundente, escala con Fuerza.
	UDreamWeaponData* Bat = Make(TEXT("Weapon_Bat"), LOCTEXT("Bat", "Bat"), EDreamWeaponCategory::Energy);
	// Especial: barrido amplio con mucho empuje. Se carga con 2 golpes.
	Bat->SpecialAttack = EDreamSpecialAttack::Sweep;
	Bat->SpecialName = LOCTEXT("BatSpecial", "Home run sweep");
	Bat->SpecialChargeHits = 2;
	Bat->SpecialRadius = 340.f;
	Bat->SpecialArcDegrees = 220.f;
	Bat->SpecialKnockback = 1800.f;
	Bat->SpecialPoiseDamage = 55.f;
	Bat->BlockDamageReduction = 0.7f;
	Bat->Mesh = CylinderMesh;
	Bat->MeshScale = FVector(0.12f, 0.12f, 0.9f);
	if (UStaticMesh* Model = DreamAssets::LoadStatic(DreamAssets::Bat))
	{
		Bat->Mesh = Model;
		Bat->MeshScale = FVector::OneVector;
	}
	Bat->Weight = 5.f;
	Bat->BaseDamage = 110.f;
	Bat->Scaling.Add(EDreamStat::Strength, EDreamScalingGrade::B);
	Bat->Scaling.Add(EDreamStat::Dexterity, EDreamScalingGrade::E);
	Bat->Requirements.Add(EDreamStat::Strength, 10);
	Bat->KnockbackForce = 700.f;
	Bat->PoiseDamage = 24.f;
	Bat->StaminaCost = 22.f;
	Bat->HitDelay = 0.3f;
	Bat->Recovery = 0.75f;
	Bat->MeleeRange = 140.f;
	Bat->MeleeArcDegrees = 120.f;

	// Almohada: casi no hace daño, pero empuja muchísimo. El arma de "tirar a los agujeros".
	UDreamWeaponData* Pillow = Make(TEXT("Weapon_Pillow"), LOCTEXT("Pillow", "Pillow"), EDreamWeaponCategory::Energy);
	// Especial: almohadazo contra el suelo que lo aparta todo alrededor.
	Pillow->SpecialAttack = EDreamSpecialAttack::Slam;
	Pillow->SpecialName = LOCTEXT("PillowSpecial", "Pillow quake");
	Pillow->SpecialChargeHits = 3;
	Pillow->SpecialRadius = 380.f;
	Pillow->SpecialArcDegrees = 360.f;
	Pillow->SpecialKnockback = 1600.f;
	Pillow->SpecialPoiseDamage = 45.f;
	Pillow->BlockDamageReduction = 0.85f;
	Pillow->Mesh = CubeMesh;
	Pillow->MeshScale = FVector(0.5f, 0.35f, 0.15f);
	if (UStaticMesh* Model = DreamAssets::LoadStatic(DreamAssets::Pillow))
	{
		Pillow->Mesh = Model;
		Pillow->MeshScale = FVector::OneVector;
	}
	Pillow->Weight = 1.5f;
	Pillow->BaseDamage = 45.f;
	Pillow->Scaling.Add(EDreamStat::Strength, EDreamScalingGrade::C);
	Pillow->Scaling.Add(EDreamStat::Dexterity, EDreamScalingGrade::D);
	Pillow->KnockbackForce = 1300.f;
	Pillow->PoiseDamage = 32.f;
	Pillow->StaminaCost = 18.f;
	Pillow->HitDelay = 0.22f;
	Pillow->Recovery = 0.55f;
	Pillow->MeleeRadius = 80.f;

	// Libro: lanza páginas. Escala con Imaginación.
	UDreamWeaponData* Book = Make(TEXT("Weapon_Book"), LOCTEXT("Book", "Storybook"), EDreamWeaponCategory::Magic);
	// Especial: un abanico de páginas encantadas.
	Book->SpecialAttack = EDreamSpecialAttack::Volley;
	Book->SpecialName = LOCTEXT("BookSpecial", "Fluttering pages");
	Book->SpecialChargeHits = 3;
	Book->SpecialProjectiles = 5;
	Book->SpecialArcDegrees = 50.f;
	Book->SpecialDamageMultiplier = 0.8f;
	Book->SpecialKnockback = 700.f;
	Book->BlockDamageReduction = 0.4f;
	Book->Mesh = CubeMesh;
	Book->MeshScale = FVector(0.3f, 0.22f, 0.08f);
	if (UStaticMesh* Model = DreamAssets::LoadStatic(DreamAssets::StoryBook))
	{
		Book->Mesh = Model;
		Book->MeshScale = FVector::OneVector;
	}
	Book->Weight = 2.f;
	Book->BaseDamage = 95.f;
	Book->Scaling.Add(EDreamStat::Imagination, EDreamScalingGrade::A);
	Book->Requirements.Add(EDreamStat::Imagination, 10);
	Book->ProjectileClass = ADreamProjectile::StaticClass();
	Book->LucidityCost = 8.f;
	Book->StaminaCost = 14.f;
	Book->KnockbackForce = 500.f;
	Book->PoiseDamage = 14.f;
	Book->HitDelay = 0.35f;
	Book->Recovery = 0.7f;

	// Pistola de dedos: rápida y barata, poco daño.
	UDreamWeaponData* FingerGun = Make(TEXT("Weapon_FingerGun"), LOCTEXT("FingerGun", "Finger gun"), EDreamWeaponCategory::Magic);
	// Especial: un "¡BANG!" enorme.
	FingerGun->SpecialAttack = EDreamSpecialAttack::BigShot;
	FingerGun->SpecialName = LOCTEXT("FingerGunSpecial", "Big bang");
	FingerGun->SpecialChargeHits = 4;
	FingerGun->SpecialDamageMultiplier = 2.5f;
	FingerGun->SpecialKnockback = 1400.f;
	FingerGun->SpecialPoiseDamage = 60.f;
	FingerGun->BlockDamageReduction = 0.35f;
	FingerGun->Mesh = ConeMesh;
	FingerGun->MeshScale = FVector(0.1f, 0.1f, 0.2f);
	if (UStaticMesh* Model = DreamAssets::LoadStatic(DreamAssets::FingerGun))
	{
		FingerGun->Mesh = Model;
		FingerGun->MeshScale = FVector::OneVector;
	}
	FingerGun->Weight = 0.5f;
	FingerGun->BaseDamage = 45.f;
	FingerGun->Scaling.Add(EDreamStat::Imagination, EDreamScalingGrade::B);
	FingerGun->Scaling.Add(EDreamStat::Dexterity, EDreamScalingGrade::D);
	FingerGun->ProjectileClass = ADreamProjectile::StaticClass();
	FingerGun->LucidityCost = 3.f;
	FingerGun->StaminaCost = 8.f;
	FingerGun->KnockbackForce = 200.f;
	FingerGun->PoiseDamage = 5.f;
	FingerGun->HitDelay = 0.12f;
	FingerGun->Recovery = 0.3f;
}

#undef LOCTEXT_NAMESPACE
