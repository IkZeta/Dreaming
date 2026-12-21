#include "Core/DreamAtticGameMode.h"

#include "AI/DreamFoox.h"
#include "Characters/DreamEnemyCharacter.h"
#include "Characters/DreamPlayerCharacter.h"
#include "Combat/DreamAttributeComponent.h"
#include "Combat/DreamWeaponData.h"
#include "Components/BoxComponent.h"
#include "Core/DreamAssets.h"
#include "Engine/StaticMesh.h"
#include "World/DreamHole.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "Camera/CameraComponent.h"
#include "World/DreamBedBossIntro.h"
#include "World/DreamItemPickup.h"
#include "World/DreamLadder.h"
#include "World/DreamNightLight.h"
#include "World/DreamTutorialDirector.h"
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

	constexpr float BedroomZ = -400.f;			// el suelo de la habitación está 4 m por debajo del desván
	constexpr float BullyRoomX = 7200.f;		// aquí empieza el tramo del Matón (el pasillo sigue hasta X 9200)
	constexpr float BullyStretchEnd = 9200.f;	// fin del tramo del Matón: luego el rellano y la trampilla
	const FVector2D BullyHole(8300.f, -100.f);	// agujero de 3,2 m pegado a la pared de -Y: se bordea por +Y
	constexpr float BullyHoleHalf = 150.f;
	constexpr float CorridorHalfWidth = 300.f;	// 6 m de ancho: estrecho pero con sitio para esquivar
}

ADreamAtticGameMode::ADreamAtticGameMode()
{
}

void ADreamAtticGameMode::SetPlayerDefaults(APawn* PlayerPawn)
{
	// Saltamos los regalos de la arena: en el desván Kroker empieza sin arma, pero ya con su pijama puesto.
	ADreamingGameMode::SetPlayerDefaults(PlayerPawn);
	if (ADreamPlayerCharacter* Player = Cast<ADreamPlayerCharacter>(PlayerPawn))
	{
		if (!Player->GetEquippedPajama())
		{
			Player->EquipPajama(GetStarterPajama());
		}
	}
}

void ADreamAtticGameMode::BuildGeometry()
{
	const float Z = Attic::BedroomZ;
	const float R = Attic::BullyRoomX;	// todo lo que va tras el pasillo del desván se mide desde aquí

	// Puerta que se cierra de golpe tras la escena (empieza oculta). Hace falta también con un mapa hecho a mano.
	DoorBlockerActor = SpawnGeometryRoot(TEXT("DreamBedroomDoor"));
	if (UStaticMesh* DoorModel = DreamAssets::LoadStatic(DreamAssets::BedroomDoor))
	{
		// Puerta doble de verdad (pivote abajo en el centro), en el hueco X R+3400..R+3800 de la pared Y 1250.
		UStaticMeshComponent* Door = AddMesh(DoorBlockerActor, DoorModel, FVector(R + 3600.f, 1250.f, Z), FVector::OneVector, Attic::WoodDark, true);
		if (Door)
		{
			Door->EmptyOverrideMaterials();
		}
	}
	else
	{
		AddMesh(DoorBlockerActor, CubeMesh, FVector(R + 3600.f, 1250.f, Z + 200.f), FVector(4.f, 0.8f, 4.f), Attic::WoodDark, true);
	}

	// Los mapas hechos a mano (L_Desvan...) ya traen su geometría y sus luces. El mapa vacío por defecto no.
	const bool bHandMadeMap = GetWorld()->GetMapName().Contains(TEXT("L_"));
	if (!bBuildProceduralGeometry || bHandMadeMap)
	{
		return; // la geometría y las luces vienen del mapa (p. ej. L_Desvan con los modelos de Blender)
	}

	AActor* G = SpawnGeometryRoot(TEXT("DreamAtticGeometry"));

	// --- Desván: pasillo largo y estrecho (X 0..9200, Y -300..300) -----------------
	// Lineal a propósito: el tutorial va de una lección a la siguiente sin perderse. El último tramo
	// (X 7200..9200) es el del Matón: sale al paso y detrás tiene el agujero, que se bordea por +Y.
	const float HalfW = Attic::CorridorHalfWidth;
	const float End = Attic::BullyStretchEnd;
	const FVector2D H = Attic::BullyHole;
	const float HH = 160.f; // medio hueco del suelo (el agujero redondo mide 3,2 m)
	// suelo con el hueco del agujero
	AddMesh(G, CubeMesh, FVector((H.X - HH) * 0.5f, 0.f, -25.f), FVector((H.X - HH) / 100.f, HalfW / 50.f, 0.5f), Attic::Wood, true);
	AddMesh(G, CubeMesh, FVector((H.X + HH + End) * 0.5f, 0.f, -25.f), FVector((End - H.X - HH) / 100.f, HalfW / 50.f, 0.5f), Attic::Wood, true);
	AddMesh(G, CubeMesh, FVector(H.X, (H.Y + HH + HalfW) * 0.5f, -25.f), FVector(HH / 50.f, (HalfW - H.Y - HH) / 100.f, 0.5f), Attic::Wood, true);
	AddMesh(G, CubeMesh, FVector(H.X, (H.Y - HH - HalfW) * 0.5f, -25.f), FVector(HH / 50.f, (H.Y - HH + HalfW) / 100.f, 0.5f), Attic::Wood, true);
	AddMesh(G, CubeMesh, FVector(End * 0.5f, HalfW + 25.f, 200.f), FVector(End / 100.f, 0.5f, 4.f), Attic::Wall, true);
	AddMesh(G, CubeMesh, FVector(End * 0.5f, -HalfW - 25.f, 200.f), FVector(End / 100.f, 0.5f, 4.f), Attic::Wall, true);
	AddMesh(G, CubeMesh, FVector(-25.f, 0.f, 200.f), FVector(0.5f, HalfW / 50.f + 1.f, 4.f), Attic::Wall, true);

	// Vigas del tejado cada 6 m, para que se lea como un desván largo (sin colisión)
	for (float X = 300.f; X < End; X += 600.f)
	{
		AddMesh(G, CubeMesh, FVector(X, 0.f, 360.f), FVector(0.3f, HalfW / 50.f, 0.3f), Attic::WoodDark, false);
	}

	// Trastos alternando lados: obligan a zigzaguear sin cortar el paso
	AddMesh(G, CubeMesh, FVector(1250.f, -200.f, 50.f), FVector(1.f, 1.f, 1.f), Attic::WoodDark, true);
	AddMesh(G, CubeMesh, FVector(2900.f, 190.f, 60.f), FVector(1.2f, 1.2f, 1.2f), Attic::WoodDark, true);
	AddMesh(G, CubeMesh, FVector(4300.f, -190.f, 60.f), FVector(1.2f, 1.2f, 1.2f), Attic::WoodDark, true);
	AddMesh(G, CubeMesh, FVector(5700.f, 200.f, 50.f), FVector(1.f, 1.f, 1.f), Attic::WoodDark, true);

	// --- Trampilla con escalera de mano (X R+2050..R+3000) -----------------------
	// Tras el tramo del Matón hay un rellano corto; al fondo, la trampilla abierta (X R+2350..R+2650)
	// por la que baja la escalera de mano 4 m hasta la planta de abajo, que da a la habitación.
	AddMesh(G, CubeMesh, FVector(R + 2200.f, 0.f, -25.f), FVector(3.f, 6.f, 0.5f), Attic::Wood, true);			// rellano
	AddMesh(G, CubeMesh, FVector(R + 2675.f, 0.f, 200.f), FVector(0.5f, 7.f, 4.f), Attic::Wall, true);			// fin del desván
	AddMesh(G, CubeMesh, FVector(R + 2500.f, 0.f, Z - 25.f), FVector(10.f, 7.f, 0.5f), Attic::BedroomFloor, true);	// suelo de abajo
	AddMesh(G, CubeMesh, FVector(R + 2500.f, 350.f, 0.f), FVector(10.f, 1.f, 8.f), Attic::Wall, true);
	AddMesh(G, CubeMesh, FVector(R + 2500.f, -350.f, 0.f), FVector(10.f, 1.f, 8.f), Attic::Wall, true);
	AddMesh(G, CubeMesh, FVector(R + 2025.f, 0.f, Z + 200.f), FVector(0.5f, 7.f, 3.5f), Attic::Wall, true);		// pared bajo el rellano

	// --- Habitación del jefe de la cama (X R+3000..R+5200, Y -1200..1200, suelo en Z -400) ---
	AddMesh(G, CubeMesh, FVector(R + 4100.f, 0.f, Z - 25.f), FVector(22.f, 24.f, 0.5f), Attic::BedroomFloor, true);
	AddMesh(G, CubeMesh, FVector(R + 4100.f, -1250.f, Z + 200.f), FVector(22.f, 1.f, 4.f), Attic::BedroomWall, true);
	AddMesh(G, CubeMesh, FVector(R + 5250.f, 0.f, Z + 200.f), FVector(1.f, 24.f, 4.f), Attic::BedroomWall, true);
	AddMesh(G, CubeMesh, FVector(R + 2950.f, 800.f, Z + 200.f), FVector(1.f, 9.f, 4.f), Attic::BedroomWall, true);
	AddMesh(G, CubeMesh, FVector(R + 2950.f, -800.f, Z + 200.f), FVector(1.f, 9.f, 4.f), Attic::BedroomWall, true);
	// Pared norte con la puerta al pasillo (X R+3400..R+3800)
	AddMesh(G, CubeMesh, FVector(R + 3200.f, 1250.f, Z + 200.f), FVector(4.f, 1.f, 4.f), Attic::BedroomWall, true);
	AddMesh(G, CubeMesh, FVector(R + 4500.f, 1250.f, Z + 200.f), FVector(14.f, 1.f, 4.f), Attic::BedroomWall, true);

	// --- Pasillo de la casa (Y 1300..2100) ---------------------------------------
	AddMesh(G, CubeMesh, FVector(R + 4200.f, 1700.f, Z - 25.f), FVector(40.f, 8.f, 0.5f), Attic::Hallway, true);
	AddMesh(G, CubeMesh, FVector(R + 4200.f, 2150.f, Z + 200.f), FVector(40.f, 1.f, 4.f), Attic::Wall, true);
	AddMesh(G, CubeMesh, FVector(R + 2150.f, 1700.f, Z + 200.f), FVector(1.f, 8.f, 4.f), Attic::Wall, true);
	AddMesh(G, CubeMesh, FVector(R + 6250.f, 1700.f, Z + 200.f), FVector(1.f, 8.f, 4.f), Attic::Wall, true);

	// --- Luz: noche tenue + lamparitas cálidas a lo largo del desván -------------
	AddSkyAndFog(G, 2.f, FLinearColor(0.6f, 0.65f, 1.f), FRotator(-55.f, 20.f, 0.f));
	for (float X = 300.f; X < R; X += 900.f)
	{
		AddPointLight(G, FVector(X, 0.f, 320.f), 5000.f, 1100.f, FLinearColor(1.f, 0.75f, 0.5f));
	}
	AddPointLight(G, FVector(R + 1000.f, 0.f, 380.f), 9000.f, 2000.f, FLinearColor(1.f, 0.7f, 0.5f));
	AddPointLight(G, FVector(R + 4100.f, 0.f, Z + 380.f), 9000.f, 2200.f, FLinearColor(0.6f, 0.5f, 1.f));
	AddPointLight(G, FVector(R + 3400.f, 1700.f, Z + 350.f), 5000.f, 1500.f, FLinearColor(1.f, 0.8f, 0.6f));
	AddPointLight(G, FVector(R + 5200.f, 1700.f, Z + 350.f), 5000.f, 1500.f, FLinearColor(1.f, 0.8f, 0.6f));
}

ADreamEnemyCharacter* ADreamAtticGameMode::SpawnFoox(const FVector& Location, float Yaw)
{
	FTransform T(FRotator(0.f, Yaw, 0.f), Location, FVector(0.75f));
	ADreamEnemyCharacter* Foox = GetWorld()->SpawnActorDeferred<ADreamEnemyCharacter>(ADreamFoox::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (Foox)
	{
		// El Foox de Tripo si está importado; si no, el de Blender.
		SetupEnemyModel(Foox, DreamAssets::LoadSkeletal(DreamAssets::Foox) ? DreamAssets::Foox : DreamAssets::FooxBlender, 40.f, 52.f, T);
		Foox->EnemyName = LOCTEXT("Foox", "Foox");
		Foox->RealityReward = 60;
		Foox->UnarmedDamage = 25.f;
		Foox->AttackCooldown = 1.8f;
		Foox->AggroRange = 750.f;
		Foox->AttackRange = 70.f; // de borde a borde
		Foox->PlaceholderColor = FLinearColor(0.9f, 0.5f, 0.15f);
		Foox->Attributes->MaxHealthScale = 0.5f; // 300: tres golpes de bate; el contraataque sí lo tumba de uno
		Foox->Attributes->MaxPoise = 20.f;
		Foox->Attributes->PoiseBrokenDuration = 1.1f;
		Foox->bFlinchOnHit = true; // cada golpe le corta el ataque
		Foox->UnarmedHitDelay = 0.42f;
		Foox->UnarmedRecovery = 1.f;
		Foox->StandoffDistance = 150.f;
		Foox->LungeDistance = 140.f; // salto corto hacia Kroker
		Foox->LungeChance = 0.3f;
		Foox->FinishSpawning(T);
	}
	return Foox;
}

ADreamEnemyCharacter* ADreamAtticGameMode::SpawnBully(const FVector& Location, float Yaw)
{
	FTransform T(FRotator(0.f, Yaw, 0.f), Location, FVector(1.5f));
	ADreamEnemyCharacter* Bully = GetWorld()->SpawnActorDeferred<ADreamEnemyCharacter>(ADreamEnemyCharacter::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (Bully)
	{
		SetupEnemyModel(Bully, DreamAssets::Maton, 70.f, 120.f, T);
		Bully->EnemyName = LOCTEXT("Bully", "Bully");
		Bully->RealityReward = 400; // con los Foox, justo para 1 nivel en la primera lucecita
		Bully->UnarmedDamage = 70.f;
		Bully->AttackCooldown = 2.f;
		Bully->AggroRange = 1000.f; // sale al paso cuando Kroker llega a su tramo del pasillo
		Bully->AttackRange = 90.f;
		Bully->KnockbackResistance = 0.6f;
		Bully->PoiseBrokenKnockbackMultiplier = 1.7f; // sale volando, pero no hasta el pasillo
		Bully->bRespawnsOnReset = false;
		Bully->PlaceholderColor = FLinearColor(0.5f, 0.15f, 0.15f);
		Bully->Attributes->MaxHealthScale = 3.5f;
		Bully->Attributes->bCannotDieFromDamage = true; // «no se le gana pegando»: hay que tirarlo al agujero
		// No sale de su tramo del pasillo persiguiendo a Kroker (X 7200..9200).
		Bully->LeashCenter = FVector((Attic::BullyRoomX + Attic::BullyStretchEnd) * 0.5f, 0.f, 0.f);
		Bully->LeashExtent = FVector2D((Attic::BullyStretchEnd - Attic::BullyRoomX) * 0.5f + 20.f, Attic::CorridorHalfWidth + 20.f);
		Bully->Attributes->MaxPoise = 80.f;
		Bully->Attributes->PoiseBrokenDuration = 3.5f;
		Bully->UnarmedHitDelay = 0.65f; // golpe lento y muy avisado
		Bully->UnarmedRecovery = 1.5f;
		Bully->HeavyAttackChance = 0.35f;
		Bully->StandoffDistance = 220.f;
		Bully->TurnRate = 240.f;
		Bully->AttackTrackingRate = 120.f;
		Bully->HitStopHeavy = 0.12f;
		Bully->LungeDistance = 260.f; // embestida de hombro, muy avisada
		Bully->LungeChance = 0.4f;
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
	const float R = Attic::BullyRoomX;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// Kroker despierta en mitad del desván
	ArenaPlayerStart = World->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), FVector(200.f, 0.f, 120.f), FRotator::ZeroRotator, Params);

	CreateTestWeapons();

	// El bate (el pijama ya lo lleva puesto)
	{
		const FTransform T(FVector(900.f, 150.f, 0.f));
		if (ADreamItemPickup* BatPickup = World->SpawnActorDeferred<ADreamItemPickup>(ADreamItemPickup::StaticClass(), T))
		{
			BatPickup->Weapon = TestWeapons[0]; // Bate
			BatPickup->FinishSpawning(T);
		}
	}

	// El gato misterioso guía el tutorial paso a paso: habla, deja el objetivo en pantalla
	// y espera a que Kroker lo haga antes de pasar al siguiente.
	if (ADreamTutorialDirector* Tutorial = World->SpawnActor<ADreamTutorialDirector>(ADreamTutorialDirector::StaticClass(), FTransform::Identity, Params))
	{
		// bCinematic: explicaciones de verdad (el gato sale de su nube). El resto son tarjetitas de controles.
		auto Step = [Tutorial](EDreamTutorialGoal Goal, const FText& Line, const FText& Objective, float StartX, float SkipX, int32 Count = 1, bool bCinematic = false)
		{
			FDreamTutorialStep& NewStep = Tutorial->Steps.AddDefaulted_GetRef();
			NewStep.Goal = Goal;
			NewStep.Line = Line;
			NewStep.Objective = Objective;
			NewStep.StartX = StartX;
			NewStep.SkipX = SkipX;
			NewStep.Count = Count;
			NewStep.bCinematic = bCinematic;
		};
		const float Never = 1.e9f;

		Step(EDreamTutorialGoal::Move,
			LOCTEXT("Cat1", "Oh... you're finally awake, Kroker. Sleeping in the middle of the attic again? Come on, stretch your legs."),
			LOCTEXT("Obj1", "Move with {Move}"), -1.e9f, 700.f, 1, true);
		Step(EDreamTutorialGoal::Look,
			LOCTEXT("Cat1b", "Look around with {Look}. The attic gets stranger every night..."),
			LOCTEXT("Obj1b", "Look around with {Look}"), -1.e9f, 700.f);
		Step(EDreamTutorialGoal::PickWeapon,
			LOCTEXT("Cat2", "Something is shining over there. Your old bat! Grab it, you'll need it."),
			LOCTEXT("Obj2", "Pick up the bat {Interact}"), 450.f, Never);
		Step(EDreamTutorialGoal::LightAttack,
			LOCTEXT("Cat4", "Try a swing. {Attack} is a quick hit; hold it ({Heavy}) for a strong one. Mind your stamina."),
			LOCTEXT("Obj4", "Attack {Attack}"), 1700.f, 2500.f);
		Step(EDreamTutorialGoal::DefeatEnemies,
			LOCTEXT("Cat5", "Foox! They're weak, don't worry. Careful though: you have nothing to heal yourself with yet."),
			LOCTEXT("Obj5", "Defeat the Foox"), 2300.f, 3900.f, 2, true);
		Step(EDreamTutorialGoal::Dodge,
			LOCTEXT("Cat6", "Now roll with {Dodge}. While you roll, nothing can hurt you. Roll towards a direction to dodge through attacks."),
			LOCTEXT("Obj6", "Roll {Dodge}"), 2600.f, 4400.f);
		Step(EDreamTutorialGoal::Block,
			LOCTEXT("Cat7", "Hold {Block} to block with your bat. Raise it just before the hit and you'll parry: they'll be wide open. Hit them right then for a critical blow."),
			LOCTEXT("Obj7", "Block {Block}"), 3000.f, 4600.f);
		Step(EDreamTutorialGoal::LockOn,
			LOCTEXT("Cat8", "More of them ahead. Lock on to one with {LockOn}. Press it again to switch to another; hold it to let go."),
			LOCTEXT("Obj8", "Lock on {LockOn}"), 4200.f, 5800.f);
		Step(EDreamTutorialGoal::DefeatEnemies,
			LOCTEXT("Cat9", "Clear the way, Kroker."),
			LOCTEXT("Obj9", "Defeat the Foox"), 4300.f, R - 300.f, 3);
		Step(EDreamTutorialGoal::Special,
			LOCTEXT("Cat10", "That's a Bully. Too tough to beat just by hitting him... Every hit you land charges your bat. With two, press {Special}: a wide swing that sends him flying."),
			LOCTEXT("Obj10", "Land 2 hits, then use your special {Special}"), R - 250.f, R + 2100.f, 1, true);
		Step(EDreamTutorialGoal::DefeatEnemies,
			LOCTEXT("Cat11", "Now push him into the hole! You don't need to empty his health."),
			LOCTEXT("Obj11", "Throw the Bully into the hole"), R - 250.f, R + 2100.f);
		Step(EDreamTutorialGoal::UseLadder,
			LOCTEXT("Cat12", "The hatch... The ladder goes down to the house. Carefully, it's very dark down there."),
			LOCTEXT("Obj12", "Climb down the ladder {Interact}"), R + 2050.f, Never);
	}

	// Foox: dos tandas, la segunda de tres
	// Los dos primeros, algo más lejos para que el gato pueda presentarlos antes de que te vean.
	SpawnFoox(FVector(3150.f, 100.f, 100.f), 180.f);
	SpawnFoox(FVector(3450.f, -100.f, 100.f), 180.f);
	SpawnFoox(FVector(4700.f, 120.f, 100.f), 180.f);
	SpawnFoox(FVector(5050.f, -120.f, 100.f), 180.f);
	SpawnFoox(FVector(5400.f, 0.f, 100.f), 180.f);

	// El Matón sale al paso en el pasillo; detrás, el agujero pegado a la pared (se bordea por +Y)
	const FVector2D HoleXY = Attic::BullyHole;
	ADreamHole* BullyHole = SpawnHole(FVector(HoleXY.X, HoleXY.Y, -100.f), FVector2D(Attic::BullyHoleHalf, Attic::BullyHoleHalf), -140.f);
	if (UStaticMesh* HoleModel = BullyHole ? DreamAssets::LoadStatic(DreamAssets::DreamHole) : nullptr)
	{
		// El modelo del agujero de sueño, a ras de suelo, donde L_Desvan tiene el suelo roto.
		BullyHole->HoleVisual->SetStaticMesh(HoleModel);
		BullyHole->HoleVisual->SetWorldLocation(FVector(HoleXY.X, HoleXY.Y, 0.f));
		BullyHole->HoleVisual->SetWorldScale3D(FVector(1.f)); // SM_DreamHole mide 4 m, como SM_Floor_4m_Hole
		BullyHole->HoleVisual->SetMaterial(0, nullptr);
	}
	SpawnBully(FVector(7650.f, 60.f, 180.f), 180.f);

	// Red de seguridad bajo todo el nivel
	SpawnHole(FVector(6500.f, 0.f, -1800.f), FVector2D(10000.f, 10000.f), -400.f);

	// Escalera de mano de la trampilla: se sube mirando a -X y arriba se sale al rellano.
	{
		const FTransform T(FRotator(0.f, 180.f, 0.f), FVector(R + 2370.f, 0.f, Z));
		if (ADreamLadder* Ladder = World->SpawnActorDeferred<ADreamLadder>(ADreamLadder::StaticClass(), T))
		{
			Ladder->Height = -Z;
			Ladder->FinishSpawning(T);
		}
	}

	// Escena del jefe de la cama al llegar a la habitación
	{
		const FTransform T(FVector(R + 3300.f, 0.f, Z + 200.f));
		if (ADreamBedBossIntro* Intro = World->SpawnActorDeferred<ADreamBedBossIntro>(ADreamBedBossIntro::StaticClass(), T))
		{
			Intro->ThrowTarget = FVector(R + 3600.f, 1650.f, Z + 100.f);
			Intro->ThrowThrough = FVector(R + 3600.f, 1250.f, Z + 130.f); // centro del hueco de la puerta
			Intro->LandingLookAt = FVector(R + 3600.f, 2050.f, Z + 50.f);
			Intro->DoorBlocker = DoorBlockerActor;
			// Habitación recogida (X R+3000..R+4500, Y -350..1200): la Cama va pegada a la pared del fondo, hacia la
			// puerta, y la cámara de la escena se queda dentro del cuarto.
			Intro->BedRoot->SetRelativeLocation(FVector(800.f, 450.f, -200.f));
			Intro->SceneCamera->SetRelativeLocation(FVector(-150.f, -450.f, 110.f));
			Intro->SceneCamera->SetRelativeRotation(FRotator(-6.f, 30.f, 0.f));
			Intro->CatLineAfter = LOCTEXT("CatBed", "...It's still too soon to face that thing, Kroker. See that night light right in front of you? Sit by it with {Interact}: you can rest to recover, or call me to grow stronger with fragmented reality. Then explore the house... and we'll come back for it.");
			Intro->FinishSpawning(T);
		}
	}

	// Primera lucecita de enchufe: justo delante de donde Kroker cae en el pasillo, para que no tenga pérdida.
	if (ADreamNightLight* HallLight = World->SpawnActor<ADreamNightLight>(ADreamNightLight::StaticClass(), FVector(R + 3600.f, 2050.f, Z), FRotator(0.f, -90.f, 0.f), Params))
	{
		HallLight->LightName = LOCTEXT("HallLight", "Hallway");
	}
	SpawnFoox(FVector(R + 5600.f, 1700.f, Z + 100.f), 180.f);
}

#undef LOCTEXT_NAMESPACE
