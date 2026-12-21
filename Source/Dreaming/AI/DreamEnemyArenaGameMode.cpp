#include "AI/DreamEnemyArenaGameMode.h"

#include "AI/DreamArmatoste.h"
#include "AI/DreamBedBoss.h"
#include "AI/DreamFoox.h"
#include "AI/DreamMaton.h"
#include "Core/DreamAssets.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "World/DreamHole.h"
#include "World/DreamNightLight.h"

#define LOCTEXT_NAMESPACE "DreamEnemyArena"

namespace EnemyArena
{
	constexpr float Tile = 400.f;
	// Suelo: X de -2800 a 5200, Y de -1600 a 1600 (20 x 8 baldosas).
	constexpr int32 MinI = -7, MaxI = 13, MinJ = -4, MaxJ = 4;

	// Sala de la Cama: X de 2800 a 5200, Y de -1600 a 1600, con la entrada en X = 2800.
	constexpr float BossRoomMinX = 2800.f;
	constexpr float BossRoomMaxX = 5200.f;

	const FLinearColor FloorA(0.45f, 0.42f, 0.6f);
	const FLinearColor FloorB(0.55f, 0.5f, 0.7f);
	const FLinearColor RoomFloor(0.62f, 0.5f, 0.42f);
	const FLinearColor WallColor(0.7f, 0.66f, 0.82f);

	/** Baldosas que faltan: agujeros fijos del Matón (al norte) y del Armatoste (al sur). */
	bool IsGap(int32 I, int32 J)
	{
		return (I == 0 && J == 2) || (I == 4 && J == -3);
	}

	FVector TileCenter(int32 I, int32 J)
	{
		return FVector((I + 0.5f) * Tile, (J + 0.5f) * Tile, 0.f);
	}

	/**
	 * Crea un enemigo. Con modelo importado, a escala 1 (los modelos ya tienen su tamaño);
	 * sin él, el cilindro provisional se agranda PlaceholderScale.
	 */
	template <typename TEnemy>
	TEnemy* SpawnEnemy(UWorld* World, const FVector& Location, float Yaw, float PlaceholderScale)
	{
		FTransform Transform(FRotator(0.f, Yaw, 0.f), Location, FVector(PlaceholderScale));
		TEnemy* Enemy = World->SpawnActorDeferred<TEnemy>(TEnemy::StaticClass(), Transform, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		if (!Enemy)
		{
			return nullptr;
		}
		const auto HasModel = [](const TSoftObjectPtr<USkeletalMesh>& Asset)
		{
			return !Asset.IsNull() && DreamAssets::LoadSkeletal(*Asset.ToSoftObjectPath().ToString()) != nullptr;
		};
		if (HasModel(Enemy->ModelAsset) || HasModel(Enemy->FallbackModelAsset))
		{
			Transform.SetScale3D(FVector::OneVector);
		}
		Enemy->FinishSpawning(Transform);
		return Enemy;
	}
}

void ADreamEnemyArenaGameMode::BuildGeometry()
{
	using namespace EnemyArena;
	AActor* Geometry = SpawnGeometryRoot(TEXT("DreamEnemyArenaGeometry"));

	for (int32 I = MinI; I < MaxI; ++I)
	{
		for (int32 J = MinJ; J < MaxJ; ++J)
		{
			if (IsGap(I, J))
			{
				continue;
			}
			const FVector Center = TileCenter(I, J);
			const bool bRoom = Center.X > BossRoomMinX;
			const FLinearColor Color = bRoom ? RoomFloor : (((I + J) & 1) ? FloorA : FloorB);
			AddMesh(Geometry, CubeMesh, Center - FVector(0.f, 0.f, 25.f), FVector(Tile / 100.f, Tile / 100.f, 0.5f), Color, true);
		}
	}

	// Paredes de la habitación (3 m de alto), con una puerta de 4 m en el lado oeste.
	const float WallHeight = 300.f;
	const float RoomCenterX = (BossRoomMinX + BossRoomMaxX) * 0.5f;
	const float RoomSizeX = BossRoomMaxX - BossRoomMinX;
	AddMesh(Geometry, CubeMesh, FVector(RoomCenterX, 1600.f, WallHeight * 0.5f), FVector(RoomSizeX / 100.f, 0.4f, WallHeight / 100.f), WallColor, true);
	AddMesh(Geometry, CubeMesh, FVector(RoomCenterX, -1600.f, WallHeight * 0.5f), FVector(RoomSizeX / 100.f, 0.4f, WallHeight / 100.f), WallColor, true);
	AddMesh(Geometry, CubeMesh, FVector(BossRoomMaxX, 0.f, WallHeight * 0.5f), FVector(0.4f, 32.f, WallHeight / 100.f), WallColor, true);
	AddMesh(Geometry, CubeMesh, FVector(BossRoomMinX, 1000.f, WallHeight * 0.5f), FVector(0.4f, 12.f, WallHeight / 100.f), WallColor, true);
	AddMesh(Geometry, CubeMesh, FVector(BossRoomMinX, -1000.f, WallHeight * 0.5f), FVector(0.4f, 12.f, WallHeight / 100.f), WallColor, true);

	AddSkyAndFog(Geometry, 6.f, FLinearColor(1.f, 0.85f, 0.95f), FRotator(-40.f, 30.f, 0.f));
	AddPointLight(Geometry, FVector(-1800.f, 0.f, 600.f), 8000.f, 2400.f, FLinearColor(0.7f, 0.6f, 1.f));
	AddPointLight(Geometry, FVector(800.f, 0.f, 600.f), 8000.f, 2600.f, FLinearColor(0.7f, 0.6f, 1.f));
	AddPointLight(Geometry, FVector(RoomCenterX, 0.f, 280.f), 12000.f, 2600.f, FLinearColor(1.f, 0.7f, 0.85f));
}

void ADreamEnemyArenaGameMode::SpawnGameplayActors()
{
	using namespace EnemyArena;
	UWorld* World = GetWorld();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ArenaPlayerStart = World->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), FVector(-2400.f, 0.f, 120.f), FRotator::ZeroRotator, Params);
	if (ADreamNightLight* Light = World->SpawnActor<ADreamNightLight>(ADreamNightLight::StaticClass(), FVector(-2500.f, 450.f, 0.f), FRotator(0.f, -90.f, 0.f), Params))
	{
		Light->LightName = LOCTEXT("EnemyArenaLight", "Enemy arena");
	}

	// Agujeros fijos donde faltan baldosas y red de seguridad bajo todo.
	SpawnHole(TileCenter(0, 2) - FVector(0.f, 0.f, 100.f), FVector2D(Tile * 0.5f, Tile * 0.5f), -140.f);
	SpawnHole(TileCenter(4, -3) - FVector(0.f, 0.f, 100.f), FVector2D(Tile * 0.5f, Tile * 0.5f), -140.f);
	SpawnHole(FVector(1200.f, 0.f, -1400.f), FVector2D(9000.f, 9000.f), -400.f);

	// Manada de Foox.
	SpawnEnemy<ADreamFoox>(World, FVector(-1100.f, 250.f, 100.f), 180.f, 1.f);
	SpawnEnemy<ADreamFoox>(World, FVector(-1000.f, -250.f, 100.f), 180.f, 1.f);
	SpawnEnemy<ADreamFoox>(World, FVector(-800.f, 0.f, 100.f), 180.f, 1.f);

	// Matón junto a su agujero, sin salir de su zona.
	if (ADreamMaton* Maton = SpawnEnemy<ADreamMaton>(World, FVector(200.f, 200.f, 150.f), 180.f, 1.5f))
	{
		Maton->LeashCenter = FVector(200.f, 0.f, 0.f);
		Maton->LeashExtent = FVector2D(800.f, 1600.f);
	}

	// Armatoste junto al otro agujero.
	if (ADreamArmatoste* Armatoste = SpawnEnemy<ADreamArmatoste>(World, FVector(1900.f, -300.f, 200.f), 180.f, 1.3f))
	{
		Armatoste->LeashCenter = FVector(1800.f, 0.f, 0.f);
		Armatoste->LeashExtent = FVector2D(900.f, 1600.f);
	}

	// La Cama: cuatro agujeros cerrados en su habitación (sobre el suelo: al abrirse, se cae a través).
	const float RoomCenterX = (BossRoomMinX + BossRoomMaxX) * 0.5f;
	TArray<ADreamHole*> BossHoles;
	const FVector2D HoleSpots[] = { FVector2D(-700.f, -800.f), FVector2D(-700.f, 800.f), FVector2D(700.f, -800.f), FVector2D(700.f, 800.f) };
	for (const FVector2D& Spot : HoleSpots)
	{
		if (ADreamHole* Hole = SpawnHole(FVector(RoomCenterX + Spot.X, Spot.Y, 0.f), FVector2D(200.f, 200.f), 2.f))
		{
			Hole->Close();
			BossHoles.Add(Hole);
		}
	}
	FTransform BedTransform(FRotator(0.f, 180.f, 0.f), FVector(RoomCenterX + 600.f, 0.f, 150.f), FVector(1.f));
	if (ADreamBedBoss* Bed = World->SpawnActorDeferred<ADreamBedBoss>(ADreamBedBoss::StaticClass(), BedTransform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn))
	{
		Bed->LeashCenter = FVector(RoomCenterX, 0.f, 0.f);
		Bed->LeashExtent = FVector2D((BossRoomMaxX - BossRoomMinX) * 0.5f, 1600.f);
		for (ADreamHole* Hole : BossHoles)
		{
			Bed->ArenaHoles.Add(Hole);
		}
		if (!DreamAssets::LoadSkeletal(DreamAssets::BedBoss))
		{
			BedTransform.SetScale3D(FVector(2.f)); // cilindro provisional grande
		}
		Bed->FinishSpawning(BedTransform);
	}
}

#undef LOCTEXT_NAMESPACE
