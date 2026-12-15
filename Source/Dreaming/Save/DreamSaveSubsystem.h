#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DreamSaveSubsystem.generated.h"

class UDreamSaveGame;
class ADreamPlayerCharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDreamOnGameSaved);

/**
 * Guardado de partida de Dreaming (un único hueco, como en el género).
 *
 * - Guarda solo (autoguardado) al encender una lucecita, al descansar, al viajar, al subir de nivel,
 *   al morir y al recoger la mancha de realidad.
 * - Una partida nueva empieza limpia y sobrescribe el hueco en el primer autoguardado.
 * - Para continuar: arranca con -DreamContinue, marca bRestoreSaveOnStart en el GameMode,
 *   llama a RequestContinue() antes de abrir el mapa (menú principal) o usa "Dreaming.Load" en la consola.
 *
 * Consola: Dreaming.Save, Dreaming.Load, Dreaming.DeleteSave y la variable dreaming.Autosave (1/0).
 */
UCLASS()
class DREAMING_API UDreamSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UDreamSaveSubsystem* Get(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Hueco de guardado. */
	static const FString SlotName;
	static constexpr int32 UserIndex = 0;

	UFUNCTION(BlueprintPure, Category = "Dreaming|Save")
	bool HasSaveOnDisk() const;

	/** Recoge el estado del mundo y del jugador y lo escribe a disco (en segundo plano). */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Save")
	bool SaveNow();

	/** Autoguardado: se agrupa y se escribe en el siguiente frame. No hace nada si dreaming.Autosave = 0. */
	static void RequestAutosave(const UObject* WorldContextObject);

	/** Lee la partida de disco y la aplica al mundo actual (teletransporta a Kroker a su lucecita). */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Save")
	bool LoadAndApply();

	/** Pide que la próxima vez que aparezca Kroker se cargue la partida (para el menú principal). */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|Save")
	void RequestContinue() { bContinueRequested = true; }

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Save")
	void DeleteSave();

	/** La llama Kroker al aparecer (un frame después de su BeginPlay, con el nivel ya montado). */
	void NotifyPlayerReady(ADreamPlayerCharacter* Player);

	// --- Marcas del mundo -----------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "Dreaming|Save", meta = (WorldContext = "WorldContextObject"))
	static void SetWorldFlag(const UObject* WorldContextObject, FName Flag, bool bSaveNow = true);

	UFUNCTION(BlueprintPure, Category = "Dreaming|Save", meta = (WorldContext = "WorldContextObject"))
	static bool HasWorldFlag(const UObject* WorldContextObject, FName Flag);

	/** Partida en memoria (la que se va rellenando y se escribe al guardar). */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Save")
	UDreamSaveGame* GetCurrentSave() const { return CurrentSave; }

	/** true mientras se aplica una partida (no se autoguarda a medias). */
	bool IsApplyingSave() const { return bApplyingSave; }

	UPROPERTY(BlueprintAssignable, Category = "Dreaming|Save")
	FDreamOnGameSaved OnGameSaved;

	static FString GetCleanMapName(const UWorld* World);

private:
	bool LoadFromDisk();
	bool ApplyToWorld(UWorld* World);
	void GatherFromWorld(UWorld* World);
	bool ShouldRestoreOnStart(const UWorld* World) const;
	void FlushAutosave();

	UPROPERTY()
	TObjectPtr<UDreamSaveGame> CurrentSave;

	TWeakObjectPtr<UWorld> RestoredWorld;
	bool bLoadedFromDisk = false;
	bool bContinueRequested = false;
	bool bApplyingSave = false;
	bool bAutosavePending = false;
};
