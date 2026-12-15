#pragma once

#include "CoreMinimal.h"
#include "Characters/DreamEnemyCharacter.h"
#include "DreamPatternEnemy.generated.h"

class ADreamPlayerCharacter;
class ADreamHole;
class ADreamProjectile;
class UStaticMesh;

/** Qué hace un golpe del repertorio de un enemigo. */
UENUM(BlueprintType)
enum class EDreamMoveKind : uint8
{
	/** Golpe en arco delante (con ArcDegrees = 360, alrededor: pisotón, onda). */
	Melee		UMETA(DisplayName = "Melee"),
	/** Embestida: avanza Advance durante ActiveTime y golpea al primer contacto. */
	Charge		UMETA(DisplayName = "Charge"),
	/** Lanza ProjectileCount proyectiles al empezar la parte activa (libros, bolas de papel...). */
	Projectile	UMETA(DisplayName = "Projectile"),
	/** Agarre: no se puede bloquear. Si atrapa, cada enemigo decide qué hace (TryGrab). */
	Grab		UMETA(DisplayName = "Grab"),
	/** Esquiva hacia atrás o a un lado (Advance = distancia). */
	Dodge		UMETA(DisplayName = "Dodge"),
	/** Lo resuelve el enemigo en OnCustomMove (p. ej. la Cama abriendo agujeros). */
	Custom		UMETA(DisplayName = "Custom")
};

/**
 * Un golpe del repertorio de un enemigo. Todos los tiempos en segundos y las distancias en cm,
 * medidas de borde a borde de las cápsulas (igual que el golpe del jugador).
 *
 * Línea de tiempo: [Windup: aviso, corrige la dirección] -> [Active: golpea] -> [Recovery: vulnerable].
 */
USTRUCT(BlueprintType)
struct FDreamEnemyMove
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
	FName Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
	EDreamMoveKind Kind = EDreamMoveKind::Melee;

	/** Animación (None = ninguna, deja la locomoción). Se estira para durar Windup + Active + Recovery. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
	EDreamAnim Anim = EDreamAnim::AttackLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Timing", meta = (ClampMin = 0))
	float Windup = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Timing", meta = (ClampMin = 0))
	float ActiveTime = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Timing", meta = (ClampMin = 0))
	float Recovery = 0.7f;

	/** Rango (borde a borde) desde el que lo elige. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Range", meta = (ClampMin = 0))
	float MinRange = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Range", meta = (ClampMin = 0))
	float MaxRange = 90.f;

	/** Alcance del golpe (borde a borde). Para los Melee de 360°, el radio. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Hit", meta = (ClampMin = 0))
	float Reach = 110.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Hit", meta = (ClampMin = 0, ClampMax = 360))
	float ArcDegrees = 110.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Hit", meta = (ClampMin = 0))
	float Damage = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Hit", meta = (ClampMin = 0))
	float PoiseDamage = 12.f;

	/** Empuje al jugador. Con los agujeros cerca, es lo que de verdad mata. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Hit", meta = (ClampMin = 0))
	float Knockback = 350.f;

	/** No se puede bloquear (ni hacer parry): hay que esquivarlo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Hit")
	bool bUnblockable = false;

	/** Cm que avanza durante la parte activa (paso adelante, salto, embestida). En Dodge, lo que se aparta. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Movement", meta = (ClampMin = 0))
	float Advance = 0.f;

	/** Al avanzar, no frena ante un agujero (la Cama embiste a lo bruto y puede caerse). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Movement")
	bool bIgnoreHoles = false;

	/** Grados por segundo que corrige la dirección durante el aviso. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Movement", meta = (ClampMin = 0))
	float TrackingRate = 200.f;

	/** Súper armadura: los golpes no le cortan el ataque (salvo si le rompen la postura). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Defense")
	bool bHyperArmor = false;

	/** Al acabar, se queda expuesto estos segundos (recibe más daño y postura). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Defense", meta = (ClampMin = 0))
	float ExposeTime = 0.f;

	/** Peso al elegirlo entre los que están a tiro. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Choice", meta = (ClampMin = 0))
	float Weight = 1.f;

	/** Multiplica el peso si hay un agujero abierto detrás del jugador (empujones, barridos). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Choice", meta = (ClampMin = 0))
	float HoleBehindPlayerWeight = 1.f;

	/** Segundos hasta poder repetir este mismo golpe. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Choice", meta = (ClampMin = 0))
	float Cooldown = 0.f;

	/** Fases (0 = la primera) en las que lo usa. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Choice", meta = (ClampMin = 0))
	int32 MinPhase = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Choice", meta = (ClampMin = 0))
	int32 MaxPhase = 99;

	/** Combo: al acabar, encadena este golpe con esta probabilidad (si el jugador sigue a tiro). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Combo")
	FName ComboNext;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Combo", meta = (ClampMin = 0, ClampMax = 1))
	float ComboChance = 0.f;

	/** Solo sale como continuación de un combo, nunca por sí solo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Combo")
	bool bComboOnly = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Projectile", meta = (ClampMin = 1))
	int32 ProjectileCount = 1;

	/** Apertura del abanico cuando lanza varios. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Projectile", meta = (ClampMin = 0))
	float ProjectileSpreadDegrees = 0.f;

	/** 0 = en línea recta; > 0 = en parábola (0,5 = arco medio). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Projectile", meta = (ClampMin = 0, ClampMax = 1))
	float ProjectileArc = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move|Projectile", meta = (ClampMin = 100))
	float ProjectileSpeed = 1400.f;

	float GetTotalTime() const { return Windup + ActiveTime + Recovery; }
};

/**
 * Enemigo con repertorio de golpes (patrones), fases por vida y lectura del jugador.
 *
 * Sobre la IA simple de ADreamEnemyCharacter (detección, correa, turnos de ataque en grupo, rodear):
 * - Elige golpes de Moves por distancia, peso, fase y enfriamiento, y encadena combos.
 * - Aviso, golpe y recuperación con tiempos propios por golpe; súper armadura y ventanas de exposición.
 * - Agujeros: no se tira solo, se aparta si tiene uno a la espalda y, si bSeeksPushAngles, se coloca para
 *   que el jugador quede entre él y un agujero antes de empujarlo.
 * - Reacciona a los ataques del jugador con una esquiva (si tiene un golpe Dodge).
 *
 * Los enemigos concretos (Foox, Matón, Armatoste, la Cama) rellenan Moves en su constructor;
 * desde un Blueprint hijo se puede cambiar todo.
 */
UCLASS(Blueprintable)
class DREAMING_API ADreamPatternEnemy : public ADreamEnemyCharacter
{
	GENERATED_BODY()

public:
	ADreamPatternEnemy();

	/** Repertorio de golpes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI|Moves")
	TArray<FDreamEnemyMove> Moves;

	/** Vida (0..1) a la que empieza cada fase, de mayor a menor. Vacío = una sola fase. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI|Phases")
	TArray<float> PhaseHealthThresholds;

	/** Al cambiar de fase se para un momento (rugido) sin poder ser aturdido. 0 = sin pausa. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI|Phases", meta = (ClampMin = 0))
	float PhaseTransitionTime = 0.f;

	/** Velocidad de los avisos por fase (1 = normal, 0,8 = un 20 % más rápidos). Índice = fase. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI|Phases")
	TArray<float> PhaseWindupScale;

	/** Probabilidad de esquivar cuando el jugador empieza un ataque cerca (necesita un golpe Dodge). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI|Reactions", meta = (ClampMin = 0, ClampMax = 1))
	float ReactiveDodgeChance = 0.f;

	/** Tras atacar, se aleja hasta la distancia de espera antes de volver (golpea y huye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI|Reactions")
	bool bRetreatAfterAttack = false;

	/** Rodea al jugador buscando dejarlo de espaldas a un agujero abierto (para empujarlo dentro). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI|Holes")
	bool bSeeksPushAngles = false;

	/** Hasta qué distancia detrás del jugador busca agujeros para los golpes con HoleBehindPlayerWeight. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI|Holes", meta = (ClampMin = 0))
	float HoleBehindPlayerDistance = 500.f;

	/** Ignora los turnos de ataque del grupo (jefes). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI")
	bool bIgnoreAttackSlots = false;

	/** Multiplicadores mientras está expuesto (tras ciertos golpes). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI|Reactions", meta = (ClampMin = 1))
	float ExposedDamageMultiplier = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dreaming|AI|Reactions", meta = (ClampMin = 1))
	float ExposedPoiseMultiplier = 2.f;

	UFUNCTION(BlueprintPure, Category = "Dreaming|AI")
	int32 GetPhase() const { return CurrentPhase; }

	UFUNCTION(BlueprintPure, Category = "Dreaming|AI")
	bool IsExposed() const { return ExposedTimeLeft > 0.f; }

	/** Nombre del golpe en curso (None si no está atacando). */
	UFUNCTION(BlueprintPure, Category = "Dreaming|AI")
	FName GetCurrentMoveName() const;

	/** Empieza un golpe por nombre (cinemáticas, Blueprints). */
	UFUNCTION(BlueprintCallable, Category = "Dreaming|AI")
	bool StartMoveByName(FName MoveName);

	virtual void ReceiveDreamHit(float Damage, float PoiseDamage, FVector Direction, float KnockbackForce, AActor* HitInstigator) override;
	virtual void ResetEnemy() override;

	// --- Eventos para Blueprint (sonido, efectos, cámara) ---

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnMoveStarted(FName MoveName);

	/** Justo cuando golpea (aunque falle): para el sonido y las partículas del impacto. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnMoveActive(FName MoveName);

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnPhaseChanged(int32 NewPhase);

	UFUNCTION(BlueprintImplementableEvent, Category = "Dreaming|Events")
	void OnExposedChanged(bool bExposed);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void TickSimpleAI(float DeltaSeconds) override;
	virtual void HandleDeath(AActor* Killer, EDreamDeathCause Cause) override;

	// --- Para los enemigos concretos ---

	/** ¿Puede usar este golpe ahora? (p. ej. el Armatoste sin libros no los lanza). */
	virtual bool CanUseMove(const FDreamEnemyMove& Move) const { return true; }

	/** Lanza los proyectiles de un golpe Projectile. Por defecto, bolas rectas o en parábola. */
	virtual void FireMoveProjectiles(const FDreamEnemyMove& Move, ADreamPlayerCharacter* Player);

	/** Golpe Grab que ha atrapado al jugador. Devuelve false para tratarlo como un golpe normal. */
	virtual bool TryGrab(const FDreamEnemyMove& Move, ADreamPlayerCharacter* Player) { return false; }

	/** Golpe Custom: se llama al empezar la parte activa. */
	virtual void OnCustomMove(const FDreamEnemyMove& Move, ADreamPlayerCharacter* Player) {}

	/** Fin (o corte) de un golpe. bInterrupted = lo han cortado (parry, postura rota, pausa). */
	virtual void OnMoveFinished(const FDreamEnemyMove& Move, bool bInterrupted) {}

	/** Una embestida ha chocado contra una pared u obstáculo sin alcanzar al jugador. */
	virtual void OnChargeBlocked(const FDreamEnemyMove& Move) {}

	virtual void OnPhaseEntered(int32 NewPhase);

	/**
	 * Lanza un proyectil del golpe hacia el jugador (con algo de anticipación), girado YawOffsetDegrees.
	 * Mesh = nullptr deja la bola por defecto. Start = punto de salida en el mundo.
	 */
	ADreamProjectile* SpawnMoveProjectile(const FDreamEnemyMove& Move, ADreamPlayerCharacter* Player, const FVector& Start,
		float YawOffsetDegrees, UStaticMesh* Mesh = nullptr, const FVector& MeshScale = FVector(0.25f));

	/** Aplica el golpe del movimiento al jugador (respeta bloqueo, parry y la invulnerabilidad de la voltereta). */
	void ApplyMoveHit(const FDreamEnemyMove& Move, ADreamPlayerCharacter* Player);

	/** ¿El jugador está dentro del golpe ahora mismo? */
	bool IsPlayerInMoveArea(const FDreamEnemyMove& Move, const ADreamPlayerCharacter* Player) const;

	void SetExposed(float Seconds);

	/** Agujero abierto detrás del jugador, visto desde este enemigo (nullptr si no hay). */
	ADreamHole* FindHoleBehind(const ADreamPlayerCharacter* Player) const;

	/** Agujero abierto más cercano a un punto (nullptr si no hay ninguno a menos de MaxDistance). */
	ADreamHole* FindNearestOpenHole(const FVector& Location, float MaxDistance) const;

	float GetEdgeGap(const ADreamPlayerCharacter* Player) const;
	FVector GetFootLocation() const;
	ADreamPlayerCharacter* GetPlayer() const;

	const FDreamEnemyMove* GetCurrentMove() const { return Moves.IsValidIndex(CurrentMoveIndex) ? &Moves[CurrentMoveIndex] : nullptr; }
	float GetCurrentMoveTime() const { return MoveTime; }
	float GetWindupScale() const;

	int32 CurrentPhase = 0;

private:
	UFUNCTION()
	void HandleHealthChanged(float Current, float Max);

	bool StartMove(int32 Index);
	void TickMove(float DeltaSeconds, ADreamPlayerCharacter* Player);
	void EndMove(bool bInterrupted);
	void TickHoleSafety(float DeltaSeconds);

	/** Elige el siguiente golpe (con o sin mirar la distancia). INDEX_NONE si no hay ninguno. */
	int32 PickMove(float Gap, bool bRequireInRange, const ADreamPlayerCharacter* Player) const;
	int32 FindMoveIndex(FName MoveName) const;
	bool TryReactiveDodge(ADreamPlayerCharacter* Player, float Gap, bool bPlayerStartedAttack);

	/** Anda en esa dirección sin meterse en un agujero (si lo hay, lo rodea). */
	void MoveAvoidingHoles(const FVector& Direction, float Scale);
	void ReturnHome(float DeltaSeconds, const FVector& DirToPlayer);
	void Strafe(float DeltaSeconds, ADreamPlayerCharacter* Player, const FVector& Dir, float Gap);

	int32 CurrentMoveIndex = INDEX_NONE;
	float MoveTime = 0.f;
	float MoveTimeScale = 1.f;
	bool bMoveActivated = false;
	bool bMoveHitLanded = false;
	FVector MoveDirection = FVector::ForwardVector;
	FVector LastTickLocation = FVector::ZeroVector;
	float MoveBlockedTime = 0.f;

	TArray<float> MoveCooldowns;
	int32 PlannedMoveIndex = INDEX_NONE;
	float PlannedMoveAge = 0.f;
	float RetreatTimeLeft = 0.f;
	float ExposedTimeLeft = 0.f;
	float PhaseTransitionLeft = 0.f;
	float DodgeCooldownLeft = 0.f;
	bool bSawPlayerWindup = false;
};
