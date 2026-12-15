#include "World/DreamTutorialDirector.h"

#include "Animation/DreamAnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Characters/DreamEnemyCharacter.h"
#include "Combat/DreamAttributeComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Characters/DreamPlayerCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/DreamAssets.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/DreamHUD.h"

ADreamTutorialDirector::ADreamTutorialDirector()
{
	PrimaryActorTick.bCanEverTick = true;

	CatSpot = CreateDefaultSubobject<USceneComponent>(TEXT("CatSpot"));
	RootComponent = CatSpot;

	CloudRoot = CreateDefaultSubobject<USceneComponent>(TEXT("CloudRoot"));
	CloudRoot->SetupAttachment(CatSpot);

	// El gato se sienta encima de la nube.
	CatPivot = CreateDefaultSubobject<USceneComponent>(TEXT("CatPivot"));
	CatPivot->SetupAttachment(CatSpot);
	CatPivot->SetRelativeLocation(FVector(0.f, 0.f, 8.f)); // panza del gato sobre la parte de arriba de la nube (+20)

	SceneCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("SceneCamera"));
	SceneCamera->SetupAttachment(CatSpot);
	SceneCamera->SetFieldOfView(62.f);

	CatFillLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CatFillLight"));
	CatFillLight->SetupAttachment(SceneCamera);
	CatFillLight->SetRelativeLocation(FVector(20.f, -40.f, 40.f));
	CatFillLight->SetIntensity(2500.f);
	CatFillLight->SetAttenuationRadius(450.f);
	CatFillLight->SetLightColor(FLinearColor(1.f, 0.9f, 0.8f));
	CatFillLight->SetCastShadows(false);
	CatFillLight->SetVisibility(false);
}

void ADreamTutorialDirector::BeginPlay()
{
	Super::BeginPlay();
	BuildCat();
	BuildCloud();
	ShowCat(false);
}

// --- El gato ------------------------------------------------------------------------

void ADreamTutorialDirector::BuildCat()
{
	USkeletalMeshComponent* CatSkeletal = nullptr;
	if (DreamAssets::SpawnCatModel(CatPivot, &CatSkeletal))
	{
		CatModel = CatSkeletal; // solo el gato de Blender tiene animaciones; el de Tripo es estático
		return;
	}

	// Sin modelo: un gatito de formas básicas, morado oscuro.
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Cone = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
	auto AddPart = [this](UStaticMesh* PartMesh, const FVector& PartLocation, const FVector& PartScale)
	{
		if (!PartMesh)
		{
			return;
		}
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetStaticMesh(PartMesh);
		Part->SetupAttachment(CatPivot);
		Part->SetRelativeLocation(PartLocation);
		Part->SetRelativeScale3D(PartScale);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->RegisterComponent();
		if (UMaterialInstanceDynamic* MID = DreamAssets::CreatePlaceholderMID(Part))
		{
			MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.12f, 0.08f, 0.2f));
		}
		CatPlaceholder.Add(Part);
	};
	AddPart(Cube, FVector(0.f, 0.f, 20.f), FVector(0.5f, 0.25f, 0.3f));
	AddPart(Sphere, FVector(30.f, 0.f, 50.f), FVector(0.3f));
	AddPart(Cone, FVector(30.f, -9.f, 70.f), FVector(0.08f, 0.08f, 0.12f));
	AddPart(Cone, FVector(30.f, 9.f, 70.f), FVector(0.08f, 0.08f, 0.12f));
}

void ADreamTutorialDirector::BuildCloud()
{
	// El gato de Tripo ya viene tumbado en su propia nube translúcida: no hace falta otra.
	if (DreamAssets::CatBringsOwnCloud())
	{
		return;
	}
	// Nube del sueño: el modelo si existe; si no, un racimo de esferas blanquecinas.
	if (UStaticMesh* CloudModel = DreamAssets::LoadStatic(DreamAssets::DreamCloud))
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetStaticMesh(CloudModel);
		Part->SetupAttachment(CloudRoot);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->RegisterComponent();
		CloudParts.Add(Part);
		return;
	}
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (!Sphere)
	{
		return;
	}
	const FVector Puffs[] = {
		{0.f, 0.f, 0.f}, {32.f, 18.f, -4.f}, {-30.f, 20.f, -6.f}, {28.f, -22.f, -5.f},
		{-26.f, -20.f, -3.f}, {0.f, 36.f, -8.f}, {0.f, -34.f, -8.f}, {8.f, 4.f, 12.f} };
	const float Sizes[] = { 0.75f, 0.55f, 0.55f, 0.5f, 0.5f, 0.45f, 0.45f, 0.5f };
	for (int32 Index = 0; Index < 8; ++Index)
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetStaticMesh(Sphere);
		Part->SetupAttachment(CloudRoot);
		Part->SetRelativeLocation(Puffs[Index]);
		Part->SetRelativeScale3D(FVector(Sizes[Index], Sizes[Index], Sizes[Index] * 0.7f));
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->RegisterComponent();
		if (UMaterialInstanceDynamic* MID = DreamAssets::CreatePlaceholderMID(Part))
		{
			MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.68f, 0.58f, 0.95f));
		}
		CloudParts.Add(Part);
	}
}

void ADreamTutorialDirector::ShowCat(bool bShow)
{
	CatSpot->SetVisibility(bShow, true);
	CatFillLight->SetVisibility(bShow);
}

void ADreamTutorialDirector::PlaceScene(const ADreamPlayerCharacter* Player)
{
	UWorld* World = GetWorld();
	const FVector PlayerLoc = Player->GetActorLocation();
	const float FeetZ = PlayerLoc.Z - Player->GetSimpleCollisionHalfHeight();
	const FVector Head = PlayerLoc + FVector(0.f, 0.f, 50.f);

	// Delante de donde mira la cámara (es lo que el jugador está viendo).
	const AController* PC = Player->GetController();
	const float Yaw = PC ? PC->GetControlRotation().Yaw : Player->GetActorRotation().Yaw;
	const FVector Forward = FRotator(0.f, Yaw, 0.f).Vector();
	const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(DreamTutorialCloud), false, Player);
	Params.AddIgnoredActor(this);

	FVector Cloud = FVector(PlayerLoc.X, PlayerLoc.Y, FeetZ + CloudHeight) + Forward * CloudDistance + Right * 60.f;
	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, Head, Cloud, ECC_WorldStatic, Params))
	{
		Cloud = Hit.Location - (Cloud - Head).GetSafeNormal() * 70.f;
	}
	// Por debajo del techo.
	if (World->LineTraceSingleByChannel(Hit, Cloud, Cloud + FVector(0.f, 0.f, 200.f), ECC_WorldStatic, Params))
	{
		Cloud.Z = FMath::Min(Cloud.Z, Hit.Location.Z - 90.f);
	}
	Cloud.Z = FMath::Max(Cloud.Z, FeetZ + 60.f);
	SetActorLocation(Cloud);
	SetActorRotation(FRotator(0.f, (PlayerLoc - Cloud).Rotation().Yaw, 0.f));

	// Cámara: a medio camino entre Kroker y la nube, algo de lado, mirando al gato.
	const FVector LookAt = Cloud + FVector(0.f, 0.f, 35.f);
	const FVector FromCloud = (Head - Cloud).GetSafeNormal2D();
	const FVector Side = FVector::CrossProduct(FVector::UpVector, FromCloud);
	FVector CamLoc = Cloud + FromCloud * 190.f + Side * 60.f + FVector(0.f, 0.f, 10.f);
	if (World->LineTraceSingleByChannel(Hit, LookAt, CamLoc, ECC_WorldStatic, Params))
	{
		CamLoc = Hit.Location + (LookAt - CamLoc).GetSafeNormal() * 30.f;
	}
	SceneCamLoc = CamLoc;
	SceneCamRot = (LookAt - CamLoc).Rotation();
	SceneCamera->SetWorldLocationAndRotation(SceneCamLoc, SceneCamRot);
}

void ADreamTutorialDirector::UpdateTravelCamera(float Alpha, bool bReturning)
{
	// Curva de Bézier cuadrática entre la cámara de juego y la de la escena, con suavizado.
	const float T = FMath::InterpEaseInOut(0.f, 1.f, FMath::Clamp(Alpha, 0.f, 1.f), 2.f);
	const float U = bReturning ? 1.f - T : T;
	const FVector A = FMath::Lerp(TravelFrom, TravelControl, U);
	const FVector B = FMath::Lerp(TravelControl, SceneCamLoc, U);
	FVector Loc = FMath::Lerp(A, B, U);
	// Nunca dentro de una pared: se recorta desde la cámara de la escena (siempre libre) como hace el brazo de la cámara.
	FHitResult WallHit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DreamCatTravel), false, this);
	// Solo escenario: ni Kroker, ni enemigos, ni el gato.
	const FCollisionObjectQueryParams SceneryOnly(ECC_WorldStatic);
	if (GetWorld()->SweepSingleByObjectType(WallHit, SceneCamLoc, Loc, FQuat::Identity, SceneryOnly, FCollisionShape::MakeSphere(12.f), Params))
	{
		Loc = WallHit.Location;
	}
	const FRotator Rot = FQuat::Slerp(TravelFromRot.Quaternion(), SceneCamRot.Quaternion(), U).Rotator();
	SceneCamera->SetWorldLocationAndRotation(Loc, Rot);
}

bool ADreamTutorialDirector::IsAnyEnemyInCombat() const
{
	for (TActorIterator<ADreamEnemyCharacter> It(GetWorld()); It; ++It)
	{
		if (It->IsInCombat())
		{
			return true;
		}
	}
	return false;
}

void ADreamTutorialDirector::ShowCard(const FDreamTutorialStep& Step)
{
	ShowCat(false);
	const float ReadTime = FMath::Max(4.f, Step.Line.ToString().Len() / 14.f);
	LineTime = ReadTime;
	if (ADreamHUD* HUD = GetHUD())
	{
		HUD->ShowCatLine(Step.Line, ReadTime);
		if (!Step.Objective.IsEmpty())
		{
			HUD->SetTutorialObjective(Step.Objective);
		}
	}
}

void ADreamTutorialDirector::SetSceneLock(ADreamPlayerCharacter* Player, bool bLock)
{
	// Kroker se queda quieto e intocable y los enemigos se congelan mientras habla el gato.
	APlayerController* PC = Cast<APlayerController>(Player->GetController());
	if (bLock)
	{
		if (PC)
		{
			Player->DisableInput(PC);
		}
		Player->StopBlocking();
		Player->GetCharacterMovement()->StopMovementImmediately();
		bWasInvulnerable = Player->Attributes->bInvulnerable;
		Player->Attributes->bInvulnerable = true;
	}
	else
	{
		if (PC)
		{
			Player->EnableInput(PC);
		}
		// Si la voltereta acabó durante la escena, no se queda invulnerable para siempre.
		Player->Attributes->bInvulnerable = bWasInvulnerable && Player->IsBusy();
	}
	for (TActorIterator<ADreamEnemyCharacter> It(GetWorld()); It; ++It)
	{
		It->SetAIPaused(bLock);
	}
}

void ADreamTutorialDirector::BeginCatScene(ADreamPlayerCharacter* Player)
{
	Scene = EDreamCatScene::TravelIn;
	SceneTime = 0.f;
	bCatHasAppearAnim = false;
	bCatHasVanishAnim = false;
	bLineShown = false;
	SetSceneLock(Player, true);

	PlaceScene(Player);
	ShowCat(true);
	CloudRoot->SetRelativeScale3D(FVector(0.01f));
	CatPivot->SetRelativeScale3D(FVector(0.01f));

	// Kroker mira hacia la nube.
	const FVector ToCloud = GetActorLocation() - Player->GetActorLocation();
	Player->SetActorRotation(FRotator(0.f, ToCloud.Rotation().Yaw, 0.f));

	// La cámara arranca donde está la de juego y viaja en curva por el lado con más sitio.
	if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
	{
		if (PC->PlayerCameraManager)
		{
			TravelFrom = PC->PlayerCameraManager->GetCameraLocation();
			TravelFromRot = PC->PlayerCameraManager->GetCameraRotation();
		}
		const FVector Head = Player->GetActorLocation() + FVector(0.f, 0.f, 50.f);
		const FVector Mid = (TravelFrom + SceneCamLoc) * 0.5f;
		const FVector Path = (SceneCamLoc - TravelFrom).GetSafeNormal2D();
		const FVector Side = FVector::CrossProduct(FVector::UpVector, Path);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(DreamTutorialTravel), false, Player);
		Params.AddIgnoredActor(this);
		float BestRoom = -1.f;
		for (const float Sign : { 1.f, -1.f })
		{
			const FVector Wanted = Head + Side * Sign * 170.f;
			FHitResult Hit;
			const float Room = GetWorld()->LineTraceSingleByChannel(Hit, Head, Wanted, ECC_WorldStatic, Params) ? Hit.Distance : 170.f;
			if (Room > BestRoom)
			{
				BestRoom = Room;
				TravelControl = FVector(Head.X, Head.Y, Mid.Z + 30.f) + Side * Sign * FMath::Max(Room - 30.f, 60.f);
			}
		}
		UpdateTravelCamera(0.f, false);
		PC->SetViewTargetWithBlend(this, 0.f);
	}
	if (ADreamHUD* HUD = GetHUD())
	{
		HUD->ClearTutorialObjective();
	}
}

void ADreamTutorialDirector::TickCatScene(ADreamPlayerCharacter* Player, const FDreamTutorialStep& Step, float DeltaSeconds)
{
	SceneTime += DeltaSeconds;
	if (Player->IsDead())
	{
		EndCatScene(Player);
		return;
	}

	switch (Scene)
	{
	case EDreamCatScene::TravelIn:
	{
		// La nube se va formando mientras la cámara llega.
		const float CloudAlpha = FMath::Clamp((SceneTime - 0.2f) / FMath::Max(TravelTime - 0.2f, 0.1f), 0.f, 1.f);
		const float Puff = FMath::InterpEaseOut(0.01f, 1.f, CloudAlpha, 2.f) * (1.f + 0.06f * FMath::Sin(SceneTime * 9.f) * (1.f - CloudAlpha));
		CloudRoot->SetRelativeScale3D(FVector(Puff));
		UpdateTravelCamera(SceneTime / FMath::Max(TravelTime, 0.05f), false);
		if (SceneTime >= TravelTime)
		{
			Scene = EDreamCatScene::Talking;
			SceneTime = 0.f;
			if (UDreamAnimInstance* Anim = CatModel ? Cast<UDreamAnimInstance>(CatModel->GetAnimInstance()) : nullptr)
			{
				bCatHasAppearAnim = Anim->PlayAction(EDreamAnim::Appear, -1.f, false, false, false, 0.f, 0.15f, EDreamAnim::Talk);
				if (!bCatHasAppearAnim)
				{
					Anim->PlayAction(EDreamAnim::Talk, -1.f, true);
				}
				bCatTalking = true;
			}
		}
		break;
	}
	case EDreamCatScene::Talking:
	{
		// Sale de la nube con un pequeño rebote.
		const float PopAlpha = FMath::Clamp(SceneTime / 0.35f, 0.f, 1.f);
		const float X = PopAlpha - 1.f;
		// Si hay animación de salir (ya sale encogida y rebota), no escalamos encima.
		const float Pop = bCatHasAppearAnim ? 1.f : FMath::Max(1.f + 2.7f * X * X * X + 1.7f * X * X, 0.01f);
		CatPivot->SetRelativeScale3D(FVector(Pop));
		CloudRoot->SetRelativeScale3D(FVector(1.f + 0.03f * FMath::Sin(SceneTime * 2.5f)));

		if (!bLineShown && SceneTime >= 0.25f)
		{
			bLineShown = true;
			const float ReadTime = FMath::Max(3.5f, Step.Line.ToString().Len() / 15.f);
			LineTime = ReadTime;
			if (ADreamHUD* HUD = GetHUD())
			{
				HUD->ShowCatLine(Step.Line, ReadTime);
			}
		}
		if (bLineShown && LineTime <= 0.f)
		{
			Scene = EDreamCatScene::Leaving;
			SceneTime = 0.f;
			UpdateCatAnimation(false);
			if (UDreamAnimInstance* Anim = CatModel ? Cast<UDreamAnimInstance>(CatModel->GetAnimInstance()) : nullptr)
			{
				bCatHasVanishAnim = Anim->PlayAction(EDreamAnim::Vanish, -1.f, false, true, false, 0.05f);
			}
			// Vuelta: hacia donde quedará la cámara de juego (detrás de Kroker, mirando a la nube).
			if (const UCameraComponent* GameCamera = Player->FindComponentByClass<UCameraComponent>())
			{
				TravelFrom = GameCamera->GetComponentLocation();
				TravelFromRot = GameCamera->GetComponentRotation();
			}
		}
		break;
	}
	case EDreamCatScene::Leaving:
	{
		// El gato vuelve a la nube y la nube se deshace mientras la cámara regresa.
		const float CatAlpha = FMath::Clamp(SceneTime / 0.3f, 0.f, 1.f);
		CatPivot->SetRelativeScale3D(FVector(bCatHasVanishAnim ? (CatAlpha >= 1.f ? 0.01f : 1.f) : FMath::Max(1.f - CatAlpha * CatAlpha, 0.01f)));
		const float CloudAlpha = FMath::Clamp((SceneTime - 0.15f) / 0.45f, 0.f, 1.f);
		CloudRoot->SetRelativeScale3D(FVector(FMath::Max(1.f - CloudAlpha, 0.01f) * (1.f + 0.25f * CloudAlpha)));
		UpdateTravelCamera(SceneTime / FMath::Max(ReturnTime, 0.05f), true);
		if (SceneTime >= FMath::Max(ReturnTime, 0.6f))
		{
			EndCatScene(Player);
		}
		break;
	}
	default:
		break;
	}
}

void ADreamTutorialDirector::EndCatScene(ADreamPlayerCharacter* Player)
{
	const bool bWasInScene = Scene != EDreamCatScene::None;
	Scene = EDreamCatScene::None;
	ShowCat(false);
	UpdateCatAnimation(false);
	if (!bWasInScene)
	{
		return;
	}
	if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
	{
		if (PC->GetViewTarget() != Player)
		{
			PC->SetViewTargetWithBlend(Player, 0.f);
		}
	}
	SetSceneLock(Player, false);

	// Desde aquí se mide lo que hace el jugador.
	StateTime = 0.f;
	MovedAccumulated = 0.f;
	LookAccumulated = 0.f;
	LastLocation = Player->GetActorLocation();
	if (const AController* PC = Player->GetController())
	{
		LastYaw = PC->GetControlRotation().Yaw;
	}
	if (Steps.IsValidIndex(CurrentStep))
	{
		const FDreamTutorialStep& Step = Steps[CurrentStep];
		CounterAtStart = GetCounter(Step.Goal, Player);
		if (ADreamHUD* HUD = GetHUD())
		{
			if (!Step.Objective.IsEmpty())
			{
				HUD->SetTutorialObjective(Step.Objective);
			}
		}
	}
}

void ADreamTutorialDirector::UpdateCatAnimation(bool bTalking)
{
	if (bTalking == bCatTalking)
	{
		return;
	}
	bCatTalking = bTalking;
	UDreamAnimInstance* Anim = CatModel ? Cast<UDreamAnimInstance>(CatModel->GetAnimInstance()) : nullptr;
	if (!Anim)
	{
		return;
	}
	if (bTalking)
	{
		Anim->PlayAction(EDreamAnim::Talk, -1.f, true);
	}
	else
	{
		Anim->StopAction(0.25f);
	}
}

// --- Pasos ---------------------------------------------------------------------------

ADreamPlayerCharacter* ADreamTutorialDirector::GetPlayer() const
{
	return Cast<ADreamPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
}

ADreamHUD* ADreamTutorialDirector::GetHUD() const
{
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	return PC ? PC->GetHUD<ADreamHUD>() : nullptr;
}

int32 ADreamTutorialDirector::GetCounter(EDreamTutorialGoal Goal, const ADreamPlayerCharacter* Player) const
{
	const FDreamActionCounters& C = Player->GetActionCounters();
	switch (Goal)
	{
	case EDreamTutorialGoal::LightAttack:	return C.LightAttacks;
	case EDreamTutorialGoal::HeavyAttack:	return C.HeavyAttacks;
	case EDreamTutorialGoal::Dodge:			return C.Dodges;
	case EDreamTutorialGoal::Block:			return C.Blocks;
	case EDreamTutorialGoal::LockOn:		return C.LockOns;
	case EDreamTutorialGoal::Special:		return C.Specials;
	case EDreamTutorialGoal::DefeatEnemies:	return C.Kills;
	case EDreamTutorialGoal::UseLadder:		return C.Climbs;
	default:								return 0;
	}
}

bool ADreamTutorialDirector::IsGoalMet(const FDreamTutorialStep& Step, const ADreamPlayerCharacter* Player) const
{
	if (Player->GetActorLocation().X > Step.SkipX)
	{
		return true;
	}
	switch (Step.Goal)
	{
	case EDreamTutorialGoal::Listen:		return LineTime <= 0.f;
	case EDreamTutorialGoal::Move:			return MovedAccumulated >= 300.f * Step.Count;
	case EDreamTutorialGoal::Look:			return LookAccumulated >= 120.f * Step.Count;
	case EDreamTutorialGoal::PickWeapon:	return Player->GetEquippedWeapon() != nullptr;
	case EDreamTutorialGoal::PickPajama:	return Player->GetEquippedPajama() != nullptr;
	case EDreamTutorialGoal::ReachX:		return Player->GetActorLocation().X >= Step.GoalX;
	case EDreamTutorialGoal::UseLadder:		return GetCounter(Step.Goal, Player) - CounterAtStart >= Step.Count && !Player->IsClimbing();
	default:								return GetCounter(Step.Goal, Player) - CounterAtStart >= Step.Count;
	}
}

void ADreamTutorialDirector::StartStep(int32 Index)
{
	CurrentStep = Index;
	bStepActive = false;
	bStepDone = false;
	StateTime = 0.f;
	if (ADreamHUD* HUD = GetHUD())
	{
		HUD->ClearTutorialObjective();
	}
	if (!Steps.IsValidIndex(Index))
	{
		ShowCat(false);
		UpdateCatAnimation(false);
	}
}

void ADreamTutorialDirector::CompleteStep()
{
	bStepDone = true;
	StateTime = 0.f;
	if (ADreamHUD* HUD = GetHUD())
	{
		if (HUD->HasTutorialObjective())
		{
			HUD->CompleteTutorialObjective(); // un momento en verde con el ✔
		}
	}
}

void ADreamTutorialDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ADreamPlayerCharacter* Player = GetPlayer();
	if (!Player)
	{
		return;
	}
	if (CurrentStep < 0)
	{
		StartStep(0);
	}
	if (IsFinished())
	{
		return;
	}

	StateTime += DeltaSeconds;
	LineTime = FMath::Max(LineTime - DeltaSeconds, 0.f);

	// Medidas para los pasos de moverse y mirar.
	const FVector Location = Player->GetActorLocation();
	MovedAccumulated += FVector::Dist2D(Location, LastLocation);
	LastLocation = Location;
	if (const AController* PC = Player->GetController())
	{
		const float Yaw = PC->GetControlRotation().Yaw;
		LookAccumulated += FMath::Abs(FRotator::NormalizeAxis(Yaw - LastYaw));
		LastYaw = Yaw;
	}

	const FDreamTutorialStep& Step = Steps[CurrentStep];

	if (bStepDone)
	{
		// Pequeña pausa con el ✔ en pantalla y luego al siguiente.
		if (StateTime >= PauseBetweenSteps)
		{
			StartStep(CurrentStep + 1);
		}
		UpdateCatAnimation(LineTime > 0.f);
		return;
	}

	if (!bStepActive)
	{
		// Esperando a que Kroker llegue a donde empieza este paso: el gato no está.
		if (Location.X < Step.StartX)
		{
			ShowCat(false);
			return;
		}
		// Si ya lo ha dejado atrás, ni se para.
		if (Location.X > Step.SkipX)
		{
			StartStep(CurrentStep + 1);
			return;
		}

		bStepActive = true;
		StateTime = 0.f;
		CounterAtStart = GetCounter(Step.Goal, Player);
		MovedAccumulated = 0.f;
		LookAccumulated = 0.f;

		if (Step.Line.IsEmpty())
		{
			EndCatScene(Player); // sin frase: solo el objetivo
			if (ADreamHUD* HUD = GetHUD())
			{
				if (!Step.Objective.IsEmpty())
				{
					HUD->SetTutorialObjective(Step.Objective);
				}
			}
		}
		else if (Step.bCinematic && !IsAnyEnemyInCombat())
		{
			BeginCatScene(Player);
		}
		else
		{
			ShowCard(Step);
		}
		return;
	}

	if (Scene != EDreamCatScene::None)
	{
		TickCatScene(Player, Step, DeltaSeconds);
		return;
	}

	// Los pasos de solo escuchar esperan a que termine la frase; el resto, a que lo haga
	// (y como mínimo un segundo, para que dé tiempo a leer el objetivo).
	if (StateTime >= 1.f && IsGoalMet(Step, Player))
	{
		CompleteStep();
	}
}
