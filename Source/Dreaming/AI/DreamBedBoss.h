#pragma once

#include "CoreMinimal.h"
#include "AI/DreamPatternEnemy.h"
#include "DreamBedBoss.generated.h"

class ADreamHole;

/**
 * La Cama: el primer jefe. Una cama con patas y dos brazos mecánicos con pinza, y los ojos en la almohada.
 * Es la misma que agarra a Kroker en la escena de llegada (ADreamBedBossIntro); esta es la pelea de verdad.
 *
 * Fase 1 (100-60 %): zarpazos con las pinzas (combo de dos), Almohadazo (golpe alrededor, se queda con los ojos
 *   expuestos), Agarre (no se puede bloquear: lo levanta y lo lanza) y Embestida por la habitación.
 * Fase 2 (60-30 %): ruge y deforma el sueño: abre agujeros en la habitación durante unos segundos (Terremoto).
 * Fase 3 (< 30 %): avisos más cortos y embestidas encadenadas.
 *
 * Los agujeros son su punto débil: embiste en línea recta sin mirar, así que si Kroker la esquiva junto a un agujero
 * abierto, la Cama se cae dentro (victoria). Si choca contra una pared se queda aturdida y expuesta.
 * Se le pueden asignar los agujeros de la habitación (ArenaHoles); si no, usa los cerrados que haya en su zona.
 */
UCLASS(Blueprintable)
class DREAMING_API ADreamBedBoss : public ADreamPatternEnemy
{
	GENERATED_BODY()

public:
	ADreamBedBoss();

	/** Agujeros de la habitación que abre al deformar el sueño. Vacío = los que empiezan cerrados en su zona. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dreaming|Boss|Holes")
	TArray<TObjectPtr<ADreamHole>> ArenaHoles;

	/** Agujeros que abre en cada Terremoto (más uno por fase a partir de la 2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Boss|Holes", meta = (ClampMin = 0))
	int32 HolesPerQuake = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Boss|Holes", meta = (ClampMin = 0.5))
	float HoleOpenSeconds = 7.f;

	/** Nunca abre un agujero a menos de esto del jugador (cm): da tiempo a reaccionar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Boss|Holes", meta = (ClampMin = 0))
	float HoleSafeDistance = 180.f;

	/** Segundos que tiene a Kroker en la pinza antes de lanzarlo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Boss|Grab", meta = (ClampMin = 0.1))
	float GrabHoldTime = 1.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Boss|Grab", meta = (ClampMin = 0))
	float GrabThrowDamage = 110.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Boss|Grab", meta = (ClampMin = 0))
	float GrabThrowKnockback = 1300.f;

	/** Hueso de la pinza que agarra (el mismo que usa la escena de llegada); si no está, FallbackGrabBone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Boss|Grab")
	FName GrabHandBone = TEXT("hand_grab");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Boss|Grab")
	FName FallbackGrabBone = TEXT("arm_l_claw");

	/** Al chocar embistiendo contra una pared: aturdida y expuesta. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Boss", meta = (ClampMin = 0))
	float ChargeCrashStun = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Boss", meta = (ClampMin = 0))
	float ChargeCrashExposeTime = 3.f;

	/** Parámetro escalar de sus materiales para el brillo de los ojos de la almohada. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|Boss")
	FName EyeGlowParameter = TEXT("EyeGlow");

	/** El jefe que está peleando ahora mismo (para la barra de jefe del HUD). nullptr si no hay pelea. */
	UFUNCTION(BlueprintPure, Category = "Dreaming|Boss", meta = (WorldContext = "WorldContextObject"))
	static ADreamBedBoss* GetActiveBoss(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "Dreaming|Boss")
	bool IsHoldingPlayer() const { return GrabbedPlayer.IsValid(); }

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnBossFightStarted();

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnBossDefeated(bool bFellIntoHole);

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnPlayerGrabbed();

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnPlayerThrown();

	/** Ha deformado el sueño: se acaban de abrir agujeros. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnDreamQuake(int32 HolesOpened);

	virtual void ResetEnemy() override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void HandleDeath(AActor* Killer, EDreamDeathCause Cause) override;

	virtual bool TryGrab(const FDreamEnemyMove& Move, ADreamPlayerCharacter* Player) override;
	virtual void OnCustomMove(const FDreamEnemyMove& Move, ADreamPlayerCharacter* Player) override;
	virtual void OnChargeBlocked(const FDreamEnemyMove& Move) override;
	virtual void OnMoveFinished(const FDreamEnemyMove& Move, bool bInterrupted) override;
	virtual void OnPhaseEntered(int32 NewPhase) override;

private:
	void UpdateGrab(float DeltaSeconds);
	void ReleasePlayer(bool bThrow);
	FVector GetGrabHoldLocation() const;
	int32 OpenDreamHoles(int32 Count);
	void CloseDreamHoles();
	void UpdateEyeGlow();

	TWeakObjectPtr<ADreamPlayerCharacter> GrabbedPlayer;
	float GrabTime = 0.f;
	float GrabStandZ = 0.f;

	TArray<TWeakObjectPtr<ADreamHole>> OpenedHoles;
	FTimerHandle HoleCloseTimer;
	bool bFightStarted = false;
	float LastEyeGlow = -1.f;
};
