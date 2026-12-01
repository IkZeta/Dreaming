#include "World/DreamLadder.h"

#include "Animation/DreamAnimInstance.h"
#include "Characters/DreamPlayerCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/DreamAssets.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

#define LOCTEXT_NAMESPACE "DreamLadder"

ADreamLadder::ADreamLadder()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	RootComponent = Base;

	BottomArea = CreateDefaultSubobject<UBoxComponent>(TEXT("BottomArea"));
	BottomArea->SetupAttachment(Base);
	BottomArea->SetBoxExtent(FVector(90.f, 80.f, 90.f));
	BottomArea->SetCollisionProfileName(TEXT("Trigger"));

	TopArea = CreateDefaultSubobject<UBoxComponent>(TEXT("TopArea"));
	TopArea->SetupAttachment(Base);
	TopArea->SetBoxExtent(FVector(90.f, 80.f, 90.f));
	TopArea->SetCollisionProfileName(TEXT("Trigger"));

	VisualRoot = CreateDefaultSubobject<USceneComponent>(TEXT("VisualRoot"));
	VisualRoot->SetupAttachment(Base);
}

void ADreamLadder::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// Zonas para interactuar: al pie (por delante) y arriba (sobre el suelo de encima).
	BottomArea->SetRelativeLocation(FVector(-BottomExitDistance * 0.7f, 0.f, 90.f));
	TopArea->SetRelativeLocation(FVector(TopExitDistance * 0.7f, 0.f, Height + 90.f));
}

void ADreamLadder::BeginPlay()
{
	Super::BeginPlay();
	BottomArea->SetRelativeLocation(FVector(-BottomExitDistance * 0.7f, 0.f, 90.f));
	TopArea->SetRelativeLocation(FVector(TopExitDistance * 0.7f, 0.f, Height + 90.f));
	BuildPlaceholderVisual();
}

void ADreamLadder::BuildPlaceholderVisual()
{
	// Modelo importado si existe (pivote abajo, mirando a +Y como el resto); si no, dos largueros y peldaños.
	if (UStaticMesh* Model = DreamAssets::LoadStatic(DreamAssets::Ladder))
	{
		UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(this, TEXT("LadderModel"));
		Mesh->SetStaticMesh(Model);
		Mesh->SetupAttachment(VisualRoot);
		Mesh->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
		Mesh->RegisterComponent();
		return;
	}

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!Cube)
	{
		return;
	}
	auto AddPart = [this, Cube](const FVector& Location, const FVector& Scale)
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetStaticMesh(Cube);
		Part->SetupAttachment(VisualRoot);
		Part->SetRelativeLocation(Location);
		Part->SetRelativeScale3D(Scale);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->RegisterComponent();
		if (UMaterialInstanceDynamic* MID = DreamAssets::CreatePlaceholderMID(Part))
		{
			MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.45f, 0.3f, 0.18f));
		}
	};

	const float Top = Height + 90.f; // los largueros asoman por arriba para agarrarse al salir
	AddPart(FVector(0.f, -28.f, Top * 0.5f), FVector(0.07f, 0.07f, Top / 100.f));
	AddPart(FVector(0.f, 28.f, Top * 0.5f), FVector(0.07f, 0.07f, Top / 100.f));
	for (float Z = 30.f; Z < Height + 40.f; Z += 35.f)
	{
		AddPart(FVector(0.f, 0.f, Z), FVector(0.05f, 0.56f, 0.05f));
	}
}

bool ADreamLadder::IsPlayerAtTop(const ADreamPlayerCharacter* Player) const
{
	return Player && Player->GetActorLocation().Z > GetActorLocation().Z + Height * 0.5f;
}

FText ADreamLadder::GetInteractionPrompt_Implementation() const
{
	const ADreamPlayerCharacter* Player = Cast<ADreamPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	return IsPlayerAtTop(Player) ? LOCTEXT("ClimbDown", "Climb down") : LOCTEXT("ClimbUp", "Climb up");
}

void ADreamLadder::Interact_Implementation(ADreamPlayerCharacter* Player)
{
	if (!Player || Climber.IsValid() || Player->IsClimbing())
	{
		return;
	}

	const bool bGoingUp = !IsPlayerAtTop(Player);
	const float HalfHeight = Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Origin = GetActorLocation();
	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	const FVector Up = FVector::UpVector;

	// Recorrido (centro de la cápsula): pie -> escalera abajo -> escalera arriba -> suelo de arriba.
	const FVector BottomExit = Origin - Forward * BottomExitDistance + Up * (HalfHeight + 2.f);
	const FVector LadderLow = Origin - Forward * ClimbOffset + Up * (HalfHeight + 15.f);
	const FVector LadderHigh = Origin - Forward * ClimbOffset + Up * (Height + HalfHeight * 0.3f);
	const FVector TopExit = Origin + Forward * TopExitDistance + Up * (Height + HalfHeight + 2.f);
	const float ClimbTime = FMath::Max((LadderHigh.Z - LadderLow.Z) / FMath::Max(ClimbSpeed, 10.f), 0.2f);

	Path.Reset();
	SegmentTimes.Reset();
	// Arriba, el paso entre la escalera y el rellano se hace en dos tramos (vertical y horizontal),
	// para que los pies no atraviesen el borde del suelo en diagonal.
	// Con 15 cm de margen sobre el marco elevado de la trampilla.
	const FVector OverHole(LadderHigh.X, LadderHigh.Y, TopExit.Z + 15.f);
	if (bGoingUp)
	{
		Path = { Player->GetActorLocation(), LadderLow, LadderHigh, OverHole, TopExit };
		SegmentTimes = { 0.25f, ClimbTime, 0.22f, 0.3f };
	}
	else
	{
		const FVector Start = Player->GetActorLocation();
		const FVector OverHoleFromStart(LadderHigh.X, LadderHigh.Y, FMath::Max(Start.Z, TopExit.Z + 15.f));
		Path = { Start, OverHoleFromStart, LadderHigh, LadderLow, BottomExit };
		SegmentTimes = { 0.3f, 0.22f, ClimbTime, 0.25f };
	}

	Climber = Player;
	Segment = 0;
	SegmentElapsed = 0.f;

	Player->SetClimbing(true);
	Player->GetCharacterMovement()->StopMovementImmediately();
	Player->GetCharacterMovement()->SetMovementMode(MOVE_None);
	Player->SetActorRotation(Forward.Rotation());
	if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
	{
		Player->DisableInput(PC);
	}

	Player->PlayDreamAnim(EDreamAnim::ClimbLadder, -1.f, true, false, false, 0.15f, 0.2f);
	OnClimbStarted(bGoingUp);
	SetActorTickEnabled(true);
}

void ADreamLadder::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ADreamPlayerCharacter* Player = Climber.Get();
	if (!Player || Player->IsDead() || !Path.IsValidIndex(Segment + 1))
	{
		FinishClimb();
		return;
	}

	SegmentElapsed += DeltaSeconds;
	const float Duration = FMath::Max(SegmentTimes[Segment], 0.01f);
	const float Alpha = FMath::Clamp(SegmentElapsed / Duration, 0.f, 1.f);
	const FVector Location = FMath::Lerp(Path[Segment], Path[Segment + 1], FMath::SmoothStep(0.f, 1.f, Alpha));
	Player->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);

	if (Alpha >= 1.f)
	{
		++Segment;
		SegmentElapsed = 0.f;
		if (!Path.IsValidIndex(Segment + 1))
		{
			FinishClimb();
		}
	}
}

void ADreamLadder::FinishClimb()
{
	SetActorTickEnabled(false);
	if (ADreamPlayerCharacter* Player = Climber.Get())
	{
		Player->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		Player->SetClimbing(false);
		if (UDreamAnimInstance* Anim = Player->GetDreamAnim())
		{
			Anim->StopAction(0.2f);
		}
		if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
		{
			Player->EnableInput(PC);
		}
	}
	Climber.Reset();
	Path.Reset();
	SegmentTimes.Reset();
}

#undef LOCTEXT_NAMESPACE
