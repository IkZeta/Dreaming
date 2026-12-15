#include "Save/DreamSaveSubsystem.h"

#include "Characters/DreamPlayerCharacter.h"
#include "Core/DreamingGameMode.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Save/DreamSaveGame.h"
#include "TimerManager.h"
#include "World/DreamBedBossIntro.h"
#include "World/DreamHole.h"
#include "World/DreamNightLight.h"

DEFINE_LOG_CATEGORY_STATIC(LogDreamSave, Log, All);

const FString UDreamSaveSubsystem::SlotName = TEXT("Dreaming_Slot0");

namespace DreamSave
{
	static int32 GAutosave = 1;
	static FAutoConsoleVariableRef CVarAutosave(
		TEXT("dreaming.Autosave"), GAutosave,
		TEXT("1 = autoguardar al encender o descansar en una lucecita, al subir de nivel, al morir, etc. 0 = no guardar solo."));

	static FAutoConsoleCommandWithWorld CmdSave(
		TEXT("Dreaming.Save"), TEXT("Guarda la partida ahora."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (UDreamSaveSubsystem* Saves = UDreamSaveSubsystem::Get(World))
			{
				Saves->SaveNow();
			}
		}));

	static FAutoConsoleCommandWithWorld CmdLoad(
		TEXT("Dreaming.Load"), TEXT("Carga la partida guardada y la aplica al mundo actual."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (UDreamSaveSubsystem* Saves = UDreamSaveSubsystem::Get(World))
			{
				Saves->LoadAndApply();
			}
		}));

	static FAutoConsoleCommandWithWorld CmdDelete(
		TEXT("Dreaming.DeleteSave"), TEXT("Borra la partida guardada."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (UDreamSaveSubsystem* Saves = UDreamSaveSubsystem::Get(World))
			{
				Saves->DeleteSave();
			}
		}));

	static ADreamPlayerCharacter* FindPlayer(UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		return PC ? Cast<ADreamPlayerCharacter>(PC->GetPawn()) : nullptr;
	}
}

UDreamSaveSubsystem* UDreamSaveSubsystem::Get(const UObject* WorldContextObject)
{
	UWorld* World = (GEngine && WorldContextObject)
		? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull)
		: nullptr;
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UDreamSaveSubsystem>() : nullptr;
}

void UDreamSaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Partida nueva por defecto; se sustituye por la de disco si se pide continuar.
	CurrentSave = Cast<UDreamSaveGame>(UGameplayStatics::CreateSaveGameObject(UDreamSaveGame::StaticClass()));
	bContinueRequested = FParse::Param(FCommandLine::Get(), TEXT("DreamContinue"));
}

FString UDreamSaveSubsystem::GetCleanMapName(const UWorld* World)
{
	return World ? UWorld::RemovePIEPrefix(World->GetMapName()) : FString();
}

bool UDreamSaveSubsystem::HasSaveOnDisk() const
{
	return UGameplayStatics::DoesSaveGameExist(SlotName, UserIndex);
}

bool UDreamSaveSubsystem::LoadFromDisk()
{
	UDreamSaveGame* Loaded = Cast<UDreamSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, UserIndex));
	if (!Loaded)
	{
		UE_LOG(LogDreamSave, Log, TEXT("No hay partida guardada en %s."), *SlotName);
		return false;
	}
	if (Loaded->SaveVersion > UDreamSaveGame::CurrentVersion)
	{
		UE_LOG(LogDreamSave, Warning, TEXT("La partida es de una versión más nueva (%d > %d): se ignora."),
			Loaded->SaveVersion, UDreamSaveGame::CurrentVersion);
		return false;
	}
	CurrentSave = Loaded;
	bLoadedFromDisk = true;
	return true;
}

// --- Guardar -------------------------------------------------------------------

void UDreamSaveSubsystem::GatherFromWorld(UWorld* World)
{
	UDreamSaveGame* Save = CurrentSave;
	if (!Save || !World)
	{
		return;
	}

	Save->SaveVersion = UDreamSaveGame::CurrentVersion;
	Save->SavedAt = FDateTime::UtcNow();
	Save->MapName = GetCleanMapName(World);

	if (ADreamPlayerCharacter* Player = DreamSave::FindPlayer(World))
	{
		Player->ExportProgress(Save);
	}

	// Las lucecitas no se apagan nunca: se suman a las que ya había (también las de otros mapas).
	for (TActorIterator<ADreamNightLight> It(World); It; ++It)
	{
		if (It->bLit)
		{
			Save->LitNightLights.Add(It->GetLightId());
		}
	}
}

bool UDreamSaveSubsystem::SaveNow()
{
	UWorld* World = GetWorld();
	if (!CurrentSave || !World || bApplyingSave)
	{
		return false;
	}
	GatherFromWorld(World);
	bAutosavePending = false;

	UGameplayStatics::AsyncSaveGameToSlot(CurrentSave, SlotName, UserIndex,
		FAsyncSaveGameToSlotDelegate::CreateWeakLambda(this, [this](const FString&, const int32, bool bSuccess)
		{
			if (bSuccess)
			{
				OnGameSaved.Broadcast();
			}
			else
			{
				UE_LOG(LogDreamSave, Warning, TEXT("No se ha podido guardar la partida en %s."), *SlotName);
			}
		}));
	return true;
}

void UDreamSaveSubsystem::RequestAutosave(const UObject* WorldContextObject)
{
	if (DreamSave::GAutosave == 0)
	{
		return;
	}
	UDreamSaveSubsystem* Saves = Get(WorldContextObject);
	UWorld* World = Saves ? Saves->GetWorld() : nullptr;
	if (!Saves || !World || Saves->bApplyingSave || Saves->bAutosavePending)
	{
		return;
	}
	// Se agrupan las peticiones del mismo frame (descansar + encender la lucecita, morir + soltar la mancha...).
	Saves->bAutosavePending = true;
	World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(Saves, &UDreamSaveSubsystem::FlushAutosave));
}

void UDreamSaveSubsystem::FlushAutosave()
{
	if (bAutosavePending)
	{
		SaveNow();
	}
}

void UDreamSaveSubsystem::DeleteSave()
{
	if (HasSaveOnDisk())
	{
		UGameplayStatics::DeleteGameInSlot(SlotName, UserIndex);
	}
	bLoadedFromDisk = false;
	UE_LOG(LogDreamSave, Log, TEXT("Partida borrada."));
}

// --- Cargar --------------------------------------------------------------------

bool UDreamSaveSubsystem::ShouldRestoreOnStart(const UWorld* World) const
{
	if (bContinueRequested)
	{
		return true;
	}
	const ADreamingGameMode* GameMode = World ? World->GetAuthGameMode<ADreamingGameMode>() : nullptr;
	return GameMode && GameMode->bRestoreSaveOnStart;
}

void UDreamSaveSubsystem::NotifyPlayerReady(ADreamPlayerCharacter* Player)
{
	UWorld* World = Player ? Player->GetWorld() : nullptr;
	if (!World || RestoredWorld.Get() == World || !ShouldRestoreOnStart(World))
	{
		return;
	}
	RestoredWorld = World;
	if (bLoadedFromDisk || LoadFromDisk())
	{
		ApplyToWorld(World);
	}
}

bool UDreamSaveSubsystem::LoadAndApply()
{
	UWorld* World = GetWorld();
	if (!World || !LoadFromDisk())
	{
		return false;
	}
	RestoredWorld = World;
	return ApplyToWorld(World);
}

bool UDreamSaveSubsystem::ApplyToWorld(UWorld* World)
{
	UDreamSaveGame* Save = CurrentSave;
	ADreamPlayerCharacter* Player = DreamSave::FindPlayer(World);
	if (!Save || !Player)
	{
		return false;
	}

	TGuardValue<bool> ApplyingGuard(bApplyingSave, true);

	Player->ImportProgress(Save);

	// Lucecitas encendidas y la de reaparición.
	ADreamNightLight* RespawnLight = nullptr;
	for (TActorIterator<ADreamNightLight> It(World); It; ++It)
	{
		const FName Id = It->GetLightId();
		if (Save->LitNightLights.Contains(Id))
		{
			It->Light();
		}
		if (!Save->RespawnNightLight.IsNone() && Id == Save->RespawnNightLight)
		{
			RespawnLight = *It;
		}
	}
	if (RespawnLight)
	{
		Player->PlaceAtNightLight(RespawnLight);
	}
	else if (!Save->RespawnNightLight.IsNone())
	{
		UE_LOG(LogDreamSave, Warning, TEXT("La lucecita de reaparición %s no está en este mapa."), *Save->RespawnNightLight.ToString());
	}

	// La mancha solo si se dejó en este mismo mapa.
	if (Save->bHasDroppedReality && Save->DroppedRealityAmount > 0 && Save->DroppedRealityMap == GetCleanMapName(World))
	{
		Player->RestoreDroppedReality(Save->DroppedRealityLocation, Save->DroppedRealityAmount);
	}

	// Agujeros sellados para siempre.
	for (TActorIterator<ADreamHole> It(World); It; ++It)
	{
		It->ApplySavedState();
	}

	// Escenas que ya se vieron (la Cama lanzando a Kroker al pasillo).
	for (TActorIterator<ADreamBedBossIntro> It(World); It; ++It)
	{
		It->ApplySavedState();
	}

	UE_LOG(LogDreamSave, Log, TEXT("Partida cargada: nivel %d, %d de realidad, %d lucecitas."),
		Save->Level, Save->Reality, Save->LitNightLights.Num());
	return true;
}

// --- Marcas del mundo ------------------------------------------------------------

void UDreamSaveSubsystem::SetWorldFlag(const UObject* WorldContextObject, FName Flag, bool bSaveNow)
{
	UDreamSaveSubsystem* Saves = Get(WorldContextObject);
	if (!Saves || !Saves->CurrentSave || Flag.IsNone())
	{
		return;
	}
	bool bAlreadySet = false;
	Saves->CurrentSave->WorldFlags.Add(Flag, &bAlreadySet);
	if (!bAlreadySet && bSaveNow)
	{
		RequestAutosave(WorldContextObject);
	}
}

bool UDreamSaveSubsystem::HasWorldFlag(const UObject* WorldContextObject, FName Flag)
{
	const UDreamSaveSubsystem* Saves = Get(WorldContextObject);
	return Saves && Saves->CurrentSave && Saves->CurrentSave->WorldFlags.Contains(Flag);
}
