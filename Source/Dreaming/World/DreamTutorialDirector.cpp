#include "World/DreamTutorialDirector.h"

#include "Animation/DreamAnimInstance.h"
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
}

void ADreamTutorialDirector::BeginPlay()
{
	Super::BeginPlay();
	BuildCat();
	ShowCat(false);
}

// --- El gato ------------------------------------------------------------------------

void ADreamTutorialDirector::BuildCat()
{
	CatModel = DreamAssets::SpawnCatModel(CatSpot);
	if (CatModel)
	{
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
		Part->SetupAttachment(CatSpot);
		Part->SetRelativeLocation(PartLocation);
		Part->SetRelativeScale3D(PartScale);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->RegisterComponent();
		if (UMaterialInstanceDynamic* MID = Part->CreateAndSetMaterialInstanceDynamic(0))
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

void ADreamTutorialDirector::ShowCat(bool bShow)
{
	CatSpot->SetVisibility(bShow, true);
}

void ADreamTutorialDirector::PlaceCatNear(const ADreamPlayerCharacter* Player)
{
	UWorld* World = GetWorld();
	const FVector PlayerLoc = Player->GetActorLocation();
	const float FeetZ = PlayerLoc.Z - Player->GetSimpleCollisionHalfHeight();
	const FVector Forward = FRotator(0.f, Player->GetActorRotation().Yaw, 0.f).Vector();
	const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(DreamTutorialCat), false, Player);
	Params.AddIgnoredActor(this);

	// Delante y un poco a la derecha; si hay pared, más cerca; si no hay suelo, a su lado.
	FVector Target = PlayerLoc + Forward * 200.f + Right * 80.f;
	FHitResult WallHit;
	if (World->LineTraceSingleByChannel(WallHit, PlayerLoc, Target, ECC_Visibility, Params))
	{
		Target = WallHit.Location - (Target - PlayerLoc).GetSafeNormal() * 50.f;
	}
	FHitResult FloorHit;
	if (World->LineTraceSingleByChannel(FloorHit, FVector(Target.X, Target.Y, FeetZ + 40.f), FVector(Target.X, Target.Y, FeetZ - 120.f), ECC_WorldStatic, Params))
	{
		Target = FloorHit.Location;
	}
	else
	{
		// Sin suelo delante (agujero, o Kroker en el aire): a su lado, sobre el suelo que haya debajo.
		Target = FVector(PlayerLoc.X, PlayerLoc.Y, FeetZ) + Right * 110.f;
		if (World->LineTraceSingleByChannel(FloorHit, Target + FVector(0.f, 0.f, 40.f), Target - FVector(0.f, 0.f, 3000.f), ECC_WorldStatic, Params))
		{
			Target = FloorHit.Location;
		}
	}
	SetActorLocation(Target);
	SetActorRotation(FRotator(0.f, (PlayerLoc - Target).Rotation().Yaw, 0.f));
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

		PlaceCatNear(Player);
		ShowCat(true);

		// Tiempo para leer: unos 14 caracteres por segundo, mínimo 4 s.
		const float ReadTime = FMath::Max(4.f, Step.Line.ToString().Len() / 14.f);
		LineTime = Step.Line.IsEmpty() ? 0.f : ReadTime;
		if (ADreamHUD* HUD = GetHUD())
		{
			if (!Step.Line.IsEmpty())
			{
				HUD->ShowCatLine(Step.Line, ReadTime);
			}
			if (!Step.Objective.IsEmpty())
			{
				HUD->SetTutorialObjective(Step.Objective);
			}
		}
		return;
	}

	// El gato mira siempre a Kroker; si este se aleja mucho, vuelve a aparecer a su lado.
	const FVector ToPlayer = Location - GetActorLocation();
	SetActorRotation(FRotator(0.f, ToPlayer.Rotation().Yaw, 0.f));
	if (ToPlayer.Size() > 900.f && StateTime > 2.f && !Player->IsClimbing())
	{
		PlaceCatNear(Player);
		StateTime = 0.f;
	}
	UpdateCatAnimation(LineTime > 0.f);

	// Los pasos de solo escuchar esperan a que termine la frase; el resto, a que lo haga
	// (y como mínimo un segundo, para que dé tiempo a leer el objetivo).
	if (StateTime >= 1.f && IsGoalMet(Step, Player))
	{
		CompleteStep();
	}
}
