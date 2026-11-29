#include "Core/DreamAtticGameMode.h"

#include "Characters/DreamEnemyCharacter.h"
#include "Characters/DreamPlayerCharacter.h"
#include "Combat/DreamAttributeComponent.h"
#include "Combat/DreamWeaponData.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "World/DreamBedBossIntro.h"
#include "World/DreamItemPickup.h"
#include "World/DreamNightLight.h"
#include "World/DreamTutorialTrigger.h"

#define LOCTEXT_NAMESPACE "DreamAttic"

namespace Attic
{
	const FLinearColor Wood(0.42f, 0.3f, 0.22f);
	const FLinearColor WoodDark(0.3f, 0.2f, 0.15f);
	const FLinearColor Wall(0.5f, 0.45f, 0.5f);
	const FLinearColor BedroomFloor(0.35f, 0.38f, 0.55f);
	const FLinearColor BedroomWall(0.55f, 0.5f, 0.7f);
	const FLinearColor Hallway(0.45f, 0.42f, 0.38f);

	constexpr float BedroomZ = -400.f;	// el suelo de la habitación está 4 m por debajo del desván
}

ADreamAtticGameMode::ADreamAtticGameMode()
{
}

void ADreamAtticGameMode::SetPlayerDefaults(APawn* PlayerPawn)
{
	// Saltamos los regalos de la arena: en el desván Kroker empieza sin nada.
	ADreamingGameMode::SetPlayerDefaults(PlayerPawn);
}

void ADreamAtticGameMode::BuildGeometry()
{
	AActor* G = SpawnGeometryRoot(TEXT("DreamAtticGeometry"));
	const float Z = Attic::BedroomZ;

	// --- Desván: pasillo (X 0..4200, Y -600..600) -------------------------------
	AddMesh(G, CubeMesh, FVector(2100.f, 0.f, -25.f), FVector(42.f, 12.f, 0.5f), Attic::Wood, true);
	AddMesh(G, CubeMesh, FVector(2100.f, 650.f, 200.f), FVector(42.f, 1.f, 4.f), Attic::Wall, true);
	AddMesh(G, CubeMesh, FVector(2100.f, -650.f, 200.f), FVector(42.f, 1.f, 4.f), Attic::Wall, true);
	AddMesh(G, CubeMesh, FVector(-50.f, 0.f, 200.f), FVector(1.f, 14.f, 4.f), Attic::Wall, true);

	// Trastos del desván para cubrirse
	AddMesh(G, CubeMesh, FVector(1100.f, -450.f, 60.f), FVector(1.2f, 1.2f, 1.2f), Attic::WoodDark, true);
	AddMesh(G, CubeMesh, FVector(2500.f, 420.f, 75.f), FVector(1.5f, 2.f, 1.5f), Attic::WoodDark, true);
	AddMesh(G, CubeMesh, FVector(3600.f, -400.f, 50.f), FVector(1.f, 1.f, 1.f), Attic::WoodDark, true);

	// --- Sala del Matón (X 4200..6200, Y -1200..1200) con un agujero en el centro --
	// Agujero: X 5000..5600, Y -300..300
	AddMesh(G, CubeMesh, FVector(4600.f, 0.f, -25.f), FVector(8.f, 24.f, 0.5f), Attic::Wood, true);
	AddMesh(G, CubeMesh, FVector(5900.f, 0.f, -25.f), FVector(6.f, 24.f, 0.5f), Attic::Wood, true);
	AddMesh(G, CubeMesh, FVector(5300.f, 750.f, -25.f), FVector(6.f, 9.f, 0.5f), Attic::Wood, true);
	AddMesh(G, CubeMesh, FVector(5300.f, -750.f, -25.f), FVector(6.f, 9.f, 0.5f), Attic::Wood, true);
	AddMesh(G, CubeMesh, FVector(5200.f, 1250.f, 200.f), FVector(20.f, 1.f, 4.f), Attic::Wall, true);
	AddMesh(G, CubeMesh, FVector(5200.f, -1250.f, 200.f), FVector(20.f, 1.f, 4.f), Attic::Wall, true);
	AddMesh(G, CubeMesh, FVector(4200.f, 950.f, 200.f), FVector(1.f, 6.f, 4.f), Attic::Wall, true);
	AddMesh(G, CubeMesh, FVector(4200.f, -950.f, 200.f), FVector(1.f, 6.f, 4.f), Attic::Wall, true);
	// Pared del fondo con el hueco de las escaleras (Y -300..300)
	AddMesh(G, CubeMesh, FVector(6250.f, 775.f, 200.f), FVector(1.f, 9.5f, 4.f), Attic::Wall, true);
	AddMesh(G, CubeMesh, FVector(6250.f, -775.f, 200.f), FVector(1.f, 9.5f, 4.f), Attic::Wall, true);

	// --- Escaleras: 10 peldaños de 40 de alto y 100 de fondo bajando hacia +X ---
	for (int32 Step = 0; Step < 10; ++Step)
	{
		const float Top = -40.f * (Step + 1);
		AddMesh(G, CubeMesh, FVector(6250.f + 100.f * Step, 0.f, Top - 20.f), FVector(1.f, 6.f, 0.4f), Attic::WoodDark, true);
	}
	AddMesh(G, CubeMesh, FVector(6700.f, 350.f, 0.f), FVector(10.f, 1.f, 8.f), Attic::Wall, true);
	AddMesh(G, CubeMesh, FVector(6700.f, -350.f, 0.f), FVector(10.f, 1.f, 8.f), Attic::Wall, true);

	// --- Habitación del jefe de la cama (X 7200..9400, Y -1200..1200, suelo en Z -400) ---
	AddMesh(G, CubeMesh, FVector(8300.f, 0.f, Z - 25.f), FVector(22.f, 24.f, 0.5f), Attic::BedroomFloor, true);
	AddMesh(G, CubeMesh, FVector(8300.f, -1250.f, Z + 200.f), FVector(22.f, 1.f, 4.f), Attic::BedroomWall, true);
	AddMesh(G, CubeMesh, FVector(9450.f, 0.f, Z + 200.f), FVector(1.f, 24.f, 4.f), Attic::BedroomWall, true);
	AddMesh(G, CubeMesh, FVector(7150.f, 800.f, Z + 200.f), FVector(1.f, 9.f, 4.f), Attic::BedroomWall, true);
	AddMesh(G, CubeMesh, FVector(7150.f, -800.f, Z + 200.f), FVector(1.f, 9.f, 4.f), Attic::BedroomWall, true);
	// Pared norte con la puerta al pasillo (X 7600..8000)
	AddMesh(G, CubeMesh, FVector(7400.f, 1250.f, Z + 200.f), FVector(4.f, 1.f, 4.f), Attic::BedroomWall, true);
	AddMesh(G, CubeMesh, FVector(8700.f, 1250.f, Z + 200.f), FVector(14.f, 1.f, 4.f), Attic::BedroomWall, true);

	// --- Pasillo de la casa (Y 1300..2100) ---------------------------------------
	AddMesh(G, CubeMesh, FVector(8400.f, 1700.f, Z - 25.f), FVector(40.f, 8.f, 0.5f), Attic::Hallway, true);
	AddMesh(G, CubeMesh, FVector(8400.f, 2150.f, Z + 200.f), FVector(40.f, 1.f, 4.f), Attic::Wall, true);
	AddMesh(G, CubeMesh, FVector(6350.f, 1700.f, Z + 200.f), FVector(1.f, 8.f, 4.f), Attic::Wall, true);
	AddMesh(G, CubeMesh, FVector(10450.f, 1700.f, Z + 200.f), FVector(1.f, 8.f, 4.f), Attic::Wall, true);

	// Puerta que se cierra de golpe tras la escena (empieza oculta)
	DoorBlockerActor = SpawnGeometryRoot(TEXT("DreamBedroomDoor"));
	AddMesh(DoorBlockerActor, CubeMesh, FVector(7800.f, 1250.f, Z + 200.f), FVector(4.f, 0.8f, 4.f), Attic::WoodDark, true);

	// --- Luz: noche tenue + lamparitas cálidas -----------------------------------
	AddSkyAndFog(G, 2.f, FLinearColor(0.6f, 0.65f, 1.f), FRotator(-55.f, 20.f, 0.f));
	for (float X = 300.f; X < 4200.f; X += 1000.f)
	{
		AddPointLight(G, FVector(X, 0.f, 350.f), 6000.f, 1400.f, FLinearColor(1.f, 0.75f, 0.5f));
	}
	AddPointLight(G, FVector(5200.f, 0.f, 380.f), 9000.f, 2000.f, FLinearColor(1.f, 0.7f, 0.5f));
	AddPointLight(G, FVector(8300.f, 0.f, Z + 380.f), 9000.f, 2200.f, FLinearColor(0.6f, 0.5f, 1.f));
	AddPointLight(G, FVector(7600.f, 1700.f, Z + 350.f), 5000.f, 1500.f, FLinearColor(1.f, 0.8f, 0.6f));
	AddPointLight(G, FVector(9400.f, 1700.f, Z + 350.f), 5000.f, 1500.f, FLinearColor(1.f, 0.8f, 0.6f));
}

ADreamEnemyCharacter* ADreamAtticGameMode::SpawnFoox(const FVector& Location, float Yaw)
{
	const FTransform T(FRotator(0.f, Yaw, 0.f), Location, FVector(0.75f));
	ADreamEnemyCharacter* Foox = GetWorld()->SpawnActorDeferred<ADreamEnemyCharacter>(ADreamEnemyCharacter::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (Foox)
	{
		Foox->EnemyName = LOCTEXT("Foox", "Foox");
		Foox->RealityReward = 60;
		Foox->UnarmedDamage = 25.f;
		Foox->AttackCooldown = 1.8f;
		Foox->AggroRange = 1100.f;
		Foox->AttackRange = 140.f;
		Foox->PlaceholderColor = FLinearColor(0.9f, 0.5f, 0.15f);
		Foox->Attributes->MaxHealthScale = 0.3f;
		Foox->Attributes->MaxPoise = 20.f;
		Foox->FinishSpawning(T);
	}
	return Foox;
}

ADreamEnemyCharacter* ADreamAtticGameMode::SpawnBully(const FVector& Location, float Yaw)
{
	const FTransform T(FRotator(0.f, Yaw, 0.f), Location, FVector(1.5f));
	ADreamEnemyCharacter* Bully = GetWorld()->SpawnActorDeferred<ADreamEnemyCharacter>(ADreamEnemyCharacter::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (Bully)
	{
		Bully->EnemyName = LOCTEXT("Bully", "Bully");
		Bully->RealityReward = 800;
		Bully->UnarmedDamage = 70.f;
		Bully->AttackCooldown = 2.f;
		Bully->AggroRange = 1600.f;
		Bully->AttackRange = 220.f;
		Bully->KnockbackResistance = 0.6f;
		Bully->PoiseBrokenKnockbackMultiplier = 2.2f;
		Bully->bRespawnsOnReset = false;
		Bully->PlaceholderColor = FLinearColor(0.5f, 0.15f, 0.15f);
		Bully->Attributes->MaxHealthScale = 3.5f;
		Bully->Attributes->MaxPoise = 80.f;
		Bully->Attributes->PoiseBrokenDuration = 3.5f;
		Bully->FinishSpawning(T);
	}
	return Bully;
}

void ADreamAtticGameMode::SpawnCatLine(const FVector& Location, const FText& InLine, const FVector& Extent)
{
	const FTransform T(Location);
	ADreamTutorialTrigger* Trigger = GetWorld()->SpawnActorDeferred<ADreamTutorialTrigger>(ADreamTutorialTrigger::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Trigger)
	{
		Trigger->Line = InLine;
		Trigger->TriggerArea->SetBoxExtent(Extent);
		Trigger->FinishSpawning(T);
	}
}

void ADreamAtticGameMode::SpawnGameplayActors()
{
	UWorld* World = GetWorld();
	const float Z = Attic::BedroomZ;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// Kroker despierta en mitad del desván
	ArenaPlayerStart = World->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), FVector(200.f, 0.f, 120.f), FRotator::ZeroRotator, Params);

	CreateTestWeapons();

	// El bate y el primer pijama
	{
		const FTransform T(FVector(900.f, 300.f, 0.f));
		if (ADreamItemPickup* BatPickup = World->SpawnActorDeferred<ADreamItemPickup>(ADreamItemPickup::StaticClass(), T))
		{
			BatPickup->Weapon = TestWeapons[0]; // Bate
			BatPickup->FinishSpawning(T);
		}
	}
	{
		const FTransform T(FVector(1500.f, -300.f, 0.f));
		if (ADreamItemPickup* PajamaPickup = World->SpawnActorDeferred<ADreamItemPickup>(ADreamItemPickup::StaticClass(), T))
		{
			PajamaPickup->Pajama = GetStarterPajama();
			PajamaPickup->FinishSpawning(T);
		}
	}

	// El gato misterioso guía el tutorial
	SpawnCatLine(FVector(550.f, 0.f, 200.f), LOCTEXT("Cat1", "Oh... you're finally awake, Kroker. Sleeping in the middle of the attic again? Move with {Move} and look around with {Look}."));
	SpawnCatLine(FVector(850.f, 0.f, 200.f), LOCTEXT("Cat2", "Something is shining over there. A bat! Grab it with {Interact}. You'll need it."), FVector(100.f, 600.f, 250.f));
	SpawnCatLine(FVector(1400.f, 0.f, 200.f), LOCTEXT("Cat3", "And your favourite pajamas. Put them on: they'll protect you from the bad dreams... a little."), FVector(100.f, 600.f, 250.f));
	SpawnCatLine(FVector(1850.f, 0.f, 200.f), LOCTEXT("Cat4", "Foox! They're weak, don't worry. {Attack} light attack, {Heavy} heavy attack, {Dodge} to dodge. Mind your stamina."));
	SpawnCatLine(FVector(2750.f, 0.f, 200.f), LOCTEXT("Cat5", "A night light. Rest there with {Interact}: you'll recover, the dream will reset... and you can use fragmented reality to grow stronger."));
	SpawnCatLine(FVector(3300.f, 0.f, 200.f), LOCTEXT("Cat6", "If they hurt you, drink some warm milk with {Heal}. The night lights refill it."));
	SpawnCatLine(FVector(4350.f, 0.f, 200.f), LOCTEXT("Cat7", "That's a Bully. Too tough to beat just by hitting him... Lock on with {LockOn}, break his poise (the golden bar) and push him into the hole. You don't need to empty his health."), FVector(150.f, 1100.f, 250.f));

	// Primera lucecita de enchufe
	if (ADreamNightLight* Light = World->SpawnActor<ADreamNightLight>(ADreamNightLight::StaticClass(), FVector(2900.f, 450.f, 0.f), FRotator(0.f, -90.f, 0.f), Params))
	{
		Light->LightName = LOCTEXT("AtticLight", "Attic");
	}

	// Foox
	SpawnFoox(FVector(2050.f, 250.f, 100.f), 180.f);
	SpawnFoox(FVector(2300.f, -250.f, 100.f), 180.f);
	SpawnFoox(FVector(3500.f, 300.f, 100.f), 180.f);
	SpawnFoox(FVector(3750.f, -200.f, 100.f), 180.f);
	SpawnFoox(FVector(3950.f, 150.f, 100.f), 180.f);

	// El Matón, junto al agujero
	SpawnHole(FVector(5300.f, 0.f, -100.f), FVector2D(300.f, 300.f), -140.f);
	SpawnBully(FVector(5300.f, 700.f, 180.f), -90.f);

	// Red de seguridad bajo todo el nivel
	SpawnHole(FVector(5000.f, 0.f, -1800.f), FVector2D(9000.f, 9000.f), -400.f);

	// Escena del jefe de la cama al llegar a la habitación
	{
		const FTransform T(FVector(7500.f, 0.f, Z + 200.f));
		if (ADreamBedBossIntro* Intro = World->SpawnActorDeferred<ADreamBedBossIntro>(ADreamBedBossIntro::StaticClass(), T))
		{
			Intro->ThrowTarget = FVector(7800.f, 1600.f, Z + 100.f);
			Intro->DoorBlocker = DoorBlockerActor;
			Intro->CatLineAfter = LOCTEXT("CatBed", "...It's still too soon to face that thing, Kroker. Explore the house, find what you need, grow stronger. Then we'll come back for it.");
			Intro->FinishSpawning(T);
		}
	}

	// El pasillo: segunda lucecita y empieza la exploración de la casa
	if (ADreamNightLight* HallLight = World->SpawnActor<ADreamNightLight>(ADreamNightLight::StaticClass(), FVector(8600.f, 1950.f, Z), FRotator(0.f, -90.f, 0.f), Params))
	{
		HallLight->LightName = LOCTEXT("HallLight", "Hallway");
	}
	SpawnFoox(FVector(9800.f, 1700.f, Z + 100.f), 180.f);
}

#undef LOCTEXT_NAMESPACE
