#include "World/DreamBedBossIntro.h"

#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/DreamAssets.h"
#include "Camera/CameraComponent.h"
#include "Characters/DreamPlayerCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Components/LocalLightComponent.h"
#include "Save/DreamSaveSubsystem.h"
#include "UI/DreamHUD.h"
#include "UObject/ConstructorHelpers.h"

namespace BedIntro
{
	constexpr float ReachTime = 0.9f;
	constexpr float LiftTime = 0.8f;
	constexpr float ThrowTime = 0.55f;
	constexpr float LandingTime = 1.4f;
	// Con A_BedBoss_Grab, la pinza suelta a Kroker en el fotograma 59 (1,97 s desde el inicio).
	constexpr float AnimReleaseTime = 1.97f;
	// Altura extra sobre el colchón, que se alcanza poco a poco al empezar a levantarlo.
	constexpr float MattressClearance = 165.f;
	constexpr float ClearanceRampTime = 0.4f;
}

ADreamBedBossIntro::ADreamBedBossIntro()
{
	PrimaryActorTick.bCanEverTick = true;

	TriggerArea = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerArea"));
	TriggerArea->SetBoxExtent(FVector(200.f, 400.f, 200.f));
	TriggerArea->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = TriggerArea;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	BedRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BedRoot"));
	BedRoot->SetupAttachment(TriggerArea);
	BedRoot->SetRelativeLocation(FVector(900.f, 0.f, -200.f));

	BedFrame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BedFrame"));
	BedFrame->SetupAttachment(BedRoot);
	BedFrame->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
	BedFrame->SetRelativeScale3D(FVector(4.f, 2.6f, 1.2f));
	BedFrame->SetStaticMesh(CubeMesh.Object);

	Headboard = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Headboard"));
	Headboard->SetupAttachment(BedRoot);
	Headboard->SetRelativeLocation(FVector(220.f, 0.f, 160.f));
	Headboard->SetRelativeScale3D(FVector(0.4f, 2.8f, 3.2f));
	Headboard->SetStaticMesh(CubeMesh.Object);

	// Brazo mecánico que agarra: gira desde el hombro (pivot) hacia Kroker.
	GrabArmPivot = CreateDefaultSubobject<USceneComponent>(TEXT("GrabArmPivot"));
	GrabArmPivot->SetupAttachment(BedRoot);
	// La habitación mide 3,9 m y el pasillo 3 m: el brazo es corto y en reposo se inclina hacia fuera,
	// para que ni él ni Kroker atraviesen el techo.
	// Hombro del lado de la puerta (+Y): lanza a Kroker hacia el pasillo sin pasar por encima del somier.
	GrabArmPivot->SetRelativeLocation(FVector(0.f, 150.f, 150.f));
	GrabArmPivot->SetRelativeRotation(FRotationMatrix::MakeFromZ(FVector(0.f, 0.87f, 0.5f)).Rotator());

	GrabArm = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GrabArm"));
	GrabArm->SetupAttachment(GrabArmPivot);
	GrabArm->SetRelativeLocation(FVector(0.f, 0.f, 100.f));
	GrabArm->SetRelativeScale3D(FVector(0.35f, 0.35f, 2.f));
	GrabArm->SetStaticMesh(CylinderMesh.Object);
	GrabArm->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	GrabHand = CreateDefaultSubobject<USceneComponent>(TEXT("GrabHand"));
	GrabHand->SetupAttachment(GrabArmPivot);
	GrabHand->SetRelativeLocation(FVector(0.f, 0.f, 200.f));

	OtherArm = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OtherArm"));
	OtherArm->SetupAttachment(BedRoot);
	OtherArm->SetRelativeLocation(FVector(0.f, -190.f, 240.f));
	OtherArm->SetRelativeRotation(FRotator(0.f, 0.f, 30.f));
	OtherArm->SetRelativeScale3D(FVector(0.35f, 0.35f, 2.2f));
	OtherArm->SetStaticMesh(CylinderMesh.Object);
	OtherArm->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	SceneCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("SceneCamera"));
	SceneCamera->SetupAttachment(TriggerArea);
	// Por debajo del techo de la habitación (Z -10 con el actor en Z -200).
	SceneCamera->SetRelativeLocation(FVector(-150.f, -700.f, 110.f));
	SceneCamera->SetRelativeRotation(FRotator(-6.f, 45.f, 0.f));
	SceneCamera->SetAutoActivate(false);
}

const FName ADreamBedBossIntro::IntroDoneFlag(TEXT("Attic.BedBossIntroDone"));

void ADreamBedBossIntro::BeginPlay()
{
	Super::BeginPlay();

	TriggerArea->OnComponentBeginOverlap.AddDynamic(this, &ADreamBedBossIntro::HandleOverlap);
	ArmRestRotation = GrabArmPivot->GetRelativeRotation();

	const FLinearColor Wood(0.35f, 0.2f, 0.15f);
	const FLinearColor Metal(0.4f, 0.42f, 0.48f);
	auto Paint = [](UStaticMeshComponent* Part, const FLinearColor& Color)
	{
		if (UMaterialInstanceDynamic* MID = DreamAssets::CreatePlaceholderMID(Part))
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
		}
	};
	// Modelo de la cama: sustituye al somier y al cabecero provisionales. Los brazos mecánicos de la escena
	// siguen siendo piezas aparte mientras no haya animaciones; el modelo mira hacia el jugador (-X).
	if (USkeletalMesh* BedModel = DreamAssets::LoadSkeletal(DreamAssets::BedBoss))
	{
		USkeletalMeshComponent* Bed = NewObject<USkeletalMeshComponent>(this, TEXT("BedModel"));
		Bed->SetSkeletalMesh(BedModel);
		Bed->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Bed->SetupAttachment(BedRoot);
		Bed->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
		Bed->RegisterComponent();
		BedMesh = Bed;
		if (UAnimSequence* BedIdle = DreamAssets::LoadAnim(TEXT("BedBoss"), TEXT("Idle")))
		{
			if (BedIdle->GetSkeleton() == BedModel->GetSkeleton())
			{
				Bed->PlayAnimation(BedIdle, true);
			}
		}
		BedFrame->SetVisibility(false);
		Headboard->SetVisibility(false);
		// El modelo trae sus brazos: los cilindros provisionales se ocultan y GrabArmPivot/GrabHand quedan como puntos.
		GrabArm->SetVisibility(false);
		OtherArm->SetVisibility(false);
	}
	else
	{
		Paint(BedFrame, Wood);
		Paint(Headboard, Wood);
	}
	Paint(GrabArm, Metal);
	Paint(OtherArm, Metal);

	if (DoorBlocker)
	{
		DoorBlocker->SetActorHiddenInGame(true);
		DoorBlocker->SetActorEnableCollision(false);
	}

	// Partida continuada: si la carga ya ocurrió, se aplica aquí; si no, la llamará ApplyToWorld.
	ApplySavedState();
}

void ADreamBedBossIntro::ApplySavedState()
{
	if (Phase == EIntroPhase::Idle && UDreamSaveSubsystem::HasWorldFlag(this, IntroDoneFlag))
	{
		// Ya se vio: la Cama se queda dormida en su sitio y la puerta del pasillo, cerrada.
		Phase = EIntroPhase::Done;
		CloseDoor();
	}
}

void ADreamBedBossIntro::CloseDoor()
{
	if (DoorBlocker)
	{
		DoorBlocker->SetActorHiddenInGame(false);
		DoorBlocker->SetActorEnableCollision(true);
	}
}

void ADreamBedBossIntro::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ADreamPlayerCharacter* Player = Cast<ADreamPlayerCharacter>(OtherActor);
	if (!Player || Player->IsDead())
	{
		return;
	}
	ApplySavedState(); // por si la partida se cargó después de BeginPlay
	// La primera vez, la escena. Si ya pasó y Kroker vuelve a bajar del desván (murió sin haber encendido la
	// lucecita), la Cama lo vuelve a lanzar al pasillo: con la puerta cerrada no habría otra salida.
	if (Phase == EIntroPhase::Idle || Phase == EIntroPhase::Done)
	{
		StartIntro(Player);
	}
}

void ADreamBedBossIntro::StartIntro(ADreamPlayerCharacter* Player)
{
	Victim = Player;
	Phase = EIntroPhase::Reach;
	PhaseTime = 0.f;
	if (DoorBlocker)
	{
		// la puerta se abre para que Kroker salga volando por ella (al repetirse, ya estaba cerrada)
		DoorBlocker->SetActorHiddenInGame(true);
		DoorBlocker->SetActorEnableCollision(false);
	}
	StandZ = Player->GetActorLocation().Z;

	// Con animación de agarre en el modelo, la Cama alarga su brazo de verdad (alcance 0,9 s, levanta 0,8 s, lanza 0,55 s).
	bBedGrabAnim = false;
	if (BedMesh)
	{
		UAnimSequence* Grab = DreamAssets::LoadAnim(TEXT("BedBoss"), TEXT("Grab"));
		if (Grab && BedMesh->GetSkeletalMeshAsset() && Grab->GetSkeleton() == BedMesh->GetSkeletalMeshAsset()->GetSkeleton())
		{
			BedMesh->PlayAnimation(Grab, false);
			bBedGrabAnim = true;
		}
	}

	// El brazo apunta hacia Kroker desde el hombro.
	const FVector ToPlayerLocal = BedRoot->GetComponentTransform().InverseTransformPosition(Player->GetActorLocation()) - GrabArmPivot->GetRelativeLocation();
	ArmReachRotation = FRotationMatrix::MakeFromZ(ToPlayerLocal.GetSafeNormal()).Rotator();

	if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
	{
		Player->DisableInput(PC);
		SceneCamera->Activate();
		DimLightsNearCamera();
		PC->SetViewTargetWithBlend(this, 0.4f);
	}
	Player->GetCharacterMovement()->StopMovementImmediately();
	OnIntroStarted();
}

void ADreamBedBossIntro::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Phase == EIntroPhase::Idle)
	{
		// Por si Kroker aparece ya dentro (teletransporte, reaparición): el solapamiento inicial no avisa.
		ADreamPlayerCharacter* Inside = Cast<ADreamPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
		if (Inside && !Inside->IsDead() && TriggerArea->IsOverlappingActor(Inside))
		{
			StartIntro(Inside);
		}
		return;
	}
	if (Phase == EIntroPhase::Done)
	{
		return;
	}

	ADreamPlayerCharacter* Player = Victim.Get();
	if (!Player)
	{
		FinishIntro();
		return;
	}

	PhaseTime += DeltaSeconds;

	switch (Phase)
	{
	case EIntroPhase::Reach:
	{
		const float Alpha = FMath::Clamp(PhaseTime / BedIntro::ReachTime, 0.f, 1.f);
		GrabArmPivot->SetRelativeRotation(FMath::Lerp(ArmRestRotation, ArmReachRotation, FMath::InterpEaseIn(0.f, 1.f, Alpha, 2.f)));
		if (bBedGrabAnim)
		{
			// La pinza no llega hasta Kroker: una fuerza del sueño lo arrastra hacia ella mientras se estira.
			if (PhaseTime < 0.3f)
			{
				GrabStart = Player->GetActorLocation();
			}
			else
			{
				Player->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
				Player->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
				const float Pull = FMath::InterpEaseIn(0.f, 1.f, FMath::Clamp((PhaseTime - 0.3f) / (BedIntro::ReachTime - 0.3f), 0.f, 1.f), 2.f);
				// Nunca por debajo de su altura de pie (la pinza baja casi hasta el suelo).
				FVector Hold = GetHandHoldLocation();
				Hold.Z = FMath::Max(Hold.Z, StandZ);
				Player->SetActorLocation(FMath::Lerp(GrabStart, Hold, Pull));
			}
		}
		if (Alpha >= 1.f)
		{
			// Lo agarra: deja de caer y queda pegado a la mano.
			Player->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
			Player->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Phase = EIntroPhase::Lift;
			// Conserva el sobrante del frame para no desfasarse de la animación.
			PhaseTime = FMath::Max(PhaseTime - BedIntro::ReachTime, 0.f);
			GrabStart = Player->GetActorLocation();
		}
		break;
	}
	case EIntroPhase::Lift:
	{
		// Con la animación, Kroker sigue a la pinza hasta el fotograma de la suelta; sin ella, tiempo fijo.
		const float LiftDuration = bBedGrabAnim ? FMath::Max(BedIntro::AnimReleaseTime - BedIntro::ReachTime, 0.1f) : BedIntro::LiftTime;
		float Alpha = FMath::Clamp(PhaseTime / LiftDuration, 0.f, 1.f);
		if (bBedGrabAnim && BedMesh)
		{
			// La suelta manda la animación: aunque haya un tirón, Kroker sale cuando la pinza abre.
			Alpha = FMath::Clamp((BedMesh->GetPosition() - BedIntro::ReachTime) / LiftDuration, 0.f, 1.f);
		}
		// Levanta el brazo con Kroker en la mano.
		GrabArmPivot->SetRelativeRotation(FMath::Lerp(ArmReachRotation, ArmRestRotation, Alpha * 0.85f));
		FVector HandHold = GetHandHoldLocation();
		if (bBedGrabAnim)
		{
			// Por encima del colchón, pero subiendo poco a poco (sin saltos de altura).
			const float Ramp = FMath::InterpEaseInOut(0.f, 1.f, FMath::Clamp(PhaseTime / BedIntro::ClearanceRampTime, 0.f, 1.f), 2.f);
			HandHold.Z = FMath::Max(HandHold.Z, StandZ + BedIntro::MattressClearance * Ramp);
			// Suavizado: absorbe los tirones de la pinza sin dejar de seguirla.
			Player->SetActorLocation(FMath::VInterpTo(Player->GetActorLocation(), HandHold, DeltaSeconds, 40.f));
		}
		else
		{
			// Lo arrastra hasta la mano poco a poco (sin teletransportarlo).
			Player->SetActorLocation(FMath::Lerp(GrabStart, HandHold, FMath::InterpEaseInOut(0.f, 1.f, Alpha, 2.f)));
		}
		if (Alpha >= 1.f)
		{
			Phase = EIntroPhase::Throw;
			PhaseTime = 0.f;

			// ¡Lanzamiento! Vuelo guiado por el centro de la puerta (sin chocar con las jambas).
			ThrowStart = Player->GetActorLocation();
		}
		break;
	}
	case EIntroPhase::Throw:
	{
		const float Alpha = FMath::Clamp(PhaseTime / BedIntro::ThrowTime, 0.f, 1.f);
		GrabArmPivot->SetRelativeRotation(FMath::Lerp(ArmRestRotation * 0.85f, ArmRestRotation, FMath::Min(Alpha * 2.f, 1.f)));

		const FVector Through = ThrowThrough.IsZero() ? (ThrowStart + ThrowTarget) * 0.5f : ThrowThrough;
		// Dos tramos rectos (hasta el centro de la puerta y de ahí al pasillo) a velocidad constante, con un pequeño arco en altura.
		const float T = Alpha;
		const float Leg1 = FVector::Dist(ThrowStart, Through);
		const float Leg2 = FVector::Dist(Through, ThrowTarget);
		const float Travel = T * (Leg1 + Leg2);
		const bool bFirstLeg = Travel < Leg1;
		const float LegT = bFirstLeg ? (Leg1 > KINDA_SMALL_NUMBER ? Travel / Leg1 : 1.f) : (Leg2 > KINDA_SMALL_NUMBER ? (Travel - Leg1) / Leg2 : 1.f);
		const FVector LegFrom = bFirstLeg ? ThrowStart : Through;
		const FVector LegTo = bFirstLeg ? Through : ThrowTarget;
		FVector Fly = FMath::Lerp(LegFrom, LegTo, FMath::Clamp(LegT, 0.f, 1.f));
		Fly.Z += FMath::Sin(T * PI) * 40.f;
		const FVector Heading = (LegTo - LegFrom).GetSafeNormal2D();
		Player->SetActorLocation(Fly);
		if (!Heading.IsNearlyZero())
		{
			Player->SetActorRotation(FRotator(0.f, Heading.Rotation().Yaw, 0.f));
		}
		if (Alpha >= 1.f)
		{
			Player->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			Player->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
			Player->GetCharacterMovement()->Velocity = Heading * 150.f;
			Phase = EIntroPhase::Landing;
			PhaseTime = 0.f;
		}
		break;
	}
	case EIntroPhase::Landing:
		if (PhaseTime >= BedIntro::LandingTime)
		{
			FinishIntro();
		}
		break;
	default:
		break;
	}
}

FVector ADreamBedBossIntro::GetHandHoldLocation() const
{
	// hand_grab si el modelo lo tiene; si no, la pinza del brazo izquierdo (el que agarra en A_BedBoss_Grab).
	static const FName HandBone(TEXT("hand_grab"));
	static const FName ClawBone(TEXT("arm_l_claw"));
	if (bBedGrabAnim && BedMesh)
	{
		const FName Bone = BedMesh->GetBoneIndex(HandBone) != INDEX_NONE ? HandBone : ClawBone;
		if (BedMesh->GetBoneIndex(Bone) != INDEX_NONE)
		{
			return BedMesh->GetBoneLocation(Bone) - FVector(0.f, 0.f, 70.f);
		}
	}
	return GrabHand->GetComponentLocation() - FVector(0.f, 0.f, 60.f);
}

void ADreamBedBossIntro::FinishIntro()
{
	Phase = EIntroPhase::Done;
	GrabArmPivot->SetRelativeRotation(ArmRestRotation);
	if (ADreamPlayerCharacter* Thrown = Victim.Get())
	{
		Thrown->MoveIgnoreActorRemove(this);
	}

	// La puerta se cierra de golpe: ahora toca explorar la casa.
	if (bBedGrabAnim && BedMesh)
	{
		if (UAnimSequence* BedIdle = DreamAssets::LoadAnim(TEXT("BedBoss"), TEXT("Idle")))
		{
			BedMesh->PlayAnimation(BedIdle, true);
		}
	}
	CloseDoor();
	// Se guarda (y se autoguarda) para que al continuar la escena no se repita.
	UDreamSaveSubsystem::SetWorldFlag(this, IntroDoneFlag);

	if (ADreamPlayerCharacter* Player = Victim.Get())
	{
		// Queda mirando a la primera lucecita para que no tenga pérdida.
		const FVector ToLook = LandingLookAt - Player->GetActorLocation();
		const bool bHasLookAt = !LandingLookAt.IsZero() && !ToLook.IsNearlyZero();
		if (bHasLookAt)
		{
			Player->SetActorRotation(FRotator(0.f, ToLook.Rotation().Yaw, 0.f));
		}

		if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
		{
			if (bHasLookAt)
			{
				PC->SetControlRotation(FRotator(-15.f, ToLook.Rotation().Yaw, 0.f));
			}
			Player->EnableInput(PC);
			PC->SetViewTargetWithBlend(Player, 0.6f);

			if (ADreamHUD* HUD = PC->GetHUD<ADreamHUD>())
			{
				if (!CatLineAfter.IsEmpty())
				{
					HUD->ShowCatLine(CatLineAfter, 9.f);
				}
			}
		}
	}
	SceneCamera->Deactivate();
	RestoreDimmedLights();
	OnIntroFinished();
}

void ADreamBedBossIntro::DimLightsNearCamera()
{
	// La bombilla junto a la cámara de la escena quema la imagen: se atenúa mientras dura y luego vuelve.
	RestoreDimmedLights();
	const FVector CamLoc = SceneCamera->GetComponentLocation();
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (*It == this)
		{
			continue;
		}
		TInlineComponentArray<ULocalLightComponent*> Lights(*It);
		for (ULocalLightComponent* Light : Lights)
		{
			if (Light && Light->IsVisible() && FVector::Dist(Light->GetComponentLocation(), CamLoc) < NearCameraLightRadius)
			{
				DimmedLights.Add(Light);
				DimmedIntensities.Add(Light->Intensity);
				Light->SetIntensity(Light->Intensity * NearCameraLightScale);
			}
		}
	}
}

void ADreamBedBossIntro::RestoreDimmedLights()
{
	for (int32 i = 0; i < DimmedLights.Num(); ++i)
	{
		if (ULocalLightComponent* Light = DimmedLights[i].Get())
		{
			Light->SetIntensity(DimmedIntensities[i]);
		}
	}
	DimmedLights.Reset();
	DimmedIntensities.Reset();
}
