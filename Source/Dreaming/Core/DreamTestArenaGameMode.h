#pragma once

#include "CoreMinimal.h"
#include "Core/DreamingGameMode.h"
#include "DreamTestArenaGameMode.generated.h"

class ADreamEnemyCharacter;
class ADreamHole;
class UDreamWeaponData;
class UDreamPajamaData;
class UDreamStickerData;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * Arena de pruebas generada por código: no necesita ningún mapa ni asset binario.
 *
 * Al darle a Play en un nivel vacío con este GameMode (es el de por defecto del proyecto
 * mientras no haya mapas de verdad) se construye:
 * - Zona de inicio con una lucecita de enchufe y dos enemigos normales.
 * - Un agujero fijo en una esquina y otro que se abre y se cierra solo.
 * - Un "puente" con vacío a los lados y un enemigo acorazado que solo muere si cae.
 * - El jugador empieza con Bate, Almohada, Libro y Pistola de dedos, y realidad
 *   fragmentada de sobra para probar el menú de subir nivel.
 * - Builds: todas las pegatinas y ceras desbloqueadas, y un "armero" al suroeste del inicio con
 *   las armas y pijamas del catálogo (DreamCatalog) para recogerlos.
 */
UCLASS()
class DREAMING_API ADreamTestArenaGameMode : public ADreamingGameMode
{
	GENERATED_BODY()

public:
	ADreamTestArenaGameMode();

	/** Realidad fragmentada con la que empieza el jugador en la arena. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena")
	int32 StartingReality = 6000;

protected:
	virtual void BeginPlay() override;
	virtual AActor* FindPlayerStart_Implementation(AController* Player, const FString& IncomingName) override;
	virtual void SetPlayerDefaults(APawn* PlayerPawn) override;

	// --- Piezas reutilizables para otros niveles generados por código (p. ej. el desván) ---

	void EnsureArenaBuilt();
	virtual void BuildGeometry();
	virtual void SpawnGameplayActors();
	void CreateTestWeapons();
	UDreamPajamaData* GetStarterPajama();

	/** Armas, pegatinas y pijamas del catálogo de builds (DreamCatalog), para probarlas en la arena. */
	void CreateBuildCatalog();

	/** "Armero" junto al inicio: las armas y pijamas nuevos en el suelo para recogerlos. */
	void SpawnBuildShowcase();

	/** Actor vacío con raíz para colgar suelo, paredes y luces. */
	AActor* SpawnGeometryRoot(const TCHAR* Name);

	/** Sol, atmósfera, luz de cielo y niebla. */
	void AddSkyAndFog(AActor* Geometry, float SunIntensity, const FLinearColor& SunColor, const FRotator& SunRotation);

	void AddPointLight(AActor* Geometry, const FVector& Location, float Intensity, float Radius, const FLinearColor& Color);

	/**
	 * Pone un modelo importado a un enemigo recién creado con SpawnActorDeferred. Si el modelo existe,
	 * deja la escala del transform en 1 (los modelos ya tienen su tamaño real) y devuelve true.
	 */
	bool SetupEnemyModel(ADreamEnemyCharacter* Enemy, const TCHAR* ModelPath, float CapsuleRadius, float CapsuleHalfHeight, FTransform& InOutTransform) const;

	UStaticMeshComponent* AddMesh(AActor* TargetActor, UStaticMesh* Mesh, const FVector& Location, const FVector& Scale, const FLinearColor& Color, bool bCollide);
	ADreamHole* SpawnHole(const FVector& Center, const FVector2D& HalfSize, float VisualZOffset, float CycleOpen = 0.f, float CycleClosed = 0.f);

	UPROPERTY()
	TObjectPtr<AActor> ArenaPlayerStart;

	UPROPERTY()
	TArray<TObjectPtr<UDreamWeaponData>> TestWeapons;

	UPROPERTY()
	TObjectPtr<UDreamPajamaData> StarterPajama;

	UPROPERTY()
	TArray<TObjectPtr<UDreamWeaponData>> CatalogWeapons;

	UPROPERTY()
	TArray<TObjectPtr<UDreamStickerData>> CatalogStickers;

	UPROPERTY()
	TArray<TObjectPtr<UDreamPajamaData>> CatalogPajamas;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> PlaneMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> ConeMesh;

	bool bArenaBuilt = false;
};
