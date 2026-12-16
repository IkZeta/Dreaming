#include "Characters/DreamPlayerCharacter.h"

#include "Core/DreamAssets.h"
#include "Engine/SkeletalMesh.h"

#include "Animation/DreamAnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Combat/DreamAttributeComponent.h"
#include "Combat/DreamBuildComponent.h"
#include "Combat/DreamPajamaData.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/DreamingGameMode.h"
#include "Engine/LocalPlayer.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputTriggers.h"
#include "Combat/DreamProjectile.h"
#include "Combat/DreamWeaponData.h"
#include "TimerManager.h"
#include "World/DreamInteractable.h"
#include "World/DreamNightLight.h"
#include "World/DreamRealityPickup.h"
#include "Save/DreamSaveSubsystem.h"

ADreamPlayerCharacter::ADreamPlayerCharacter()
{
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 600.f, 0.f);
	Move->MaxWalkSpeed = 450.f;
	Move->JumpZVelocity = 520.f;
	Move->AirControl = 0.3f;
	Move->BrakingDecelerationWalking = 2000.f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	// Cámara al hombro, como en el resto del género: cerca, desplazada a la derecha y un poco alta.
	// Cámara baja y algo más cerca: el desván y la casa tienen techos bajos y no debe chocar con ellos.
	CameraBoom->TargetArmLength = 250.f;
	CameraBoom->SocketOffset = FVector(0.f, 55.f, 22.f);
	CameraBoom->TargetOffset = FVector(0.f, 0.f, 10.f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 14.f;
	CameraBoom->bEnableCameraRotationLag = true;
	CameraBoom->CameraRotationLagSpeed = 18.f;
	CameraBoom->ProbeSize = 14.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->SetFieldOfView(80.f);

	RealityPickupClass = ADreamRealityPickup::StaticClass();

	Build = CreateDefaultSubobject<UDreamBuildComponent>(TEXT("Build"));

	// Modelo de Kroker: el de Tripo y, si aún no está, el de Blender (sin ninguno, las formas provisionales).
	ModelAsset = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(DreamAssets::Kroker));
	FallbackModelAsset = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(DreamAssets::KrokerBlender));
	ModelCapsuleRadius = 35.f;
	ModelCapsuleHalfHeight = 78.f;
}

void ADreamPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	RespawnTransform = GetActorTransform();
	EyeDropCharges = bHasEyeDrops ? MaxEyeDropCharges : 0;
	if (!EquippedWeapon && WeaponSlots.Num() > 0)
	{
		EquipWeapon(WeaponSlots[0]);
	}
	EquipPajama(EquippedPajama);
	LastSafeLocation = GetActorLocation();
	SafeLocationCandidate = LastSafeLocation;

	// Un frame después, con el nivel ya montado, por si hay que continuar una partida guardada.
	GetWorldTimerManager().SetTimerForNextTick(this, &ADreamPlayerCharacter::NotifySaveSystemReady);
}

// --- Input -----------------------------------------------------------------

void ADreamPlayerCharacter::BuildDefaultInputIfNeeded()
{
	auto MakeAction = [this](TObjectPtr<UInputAction>& Action, const TCHAR* Name, EInputActionValueType Type)
	{
		if (!Action)
		{
			Action = NewObject<UInputAction>(this, Name);
			Action->ValueType = Type;
		}
	};

	MakeAction(MoveAction, TEXT("IA_Move"), EInputActionValueType::Axis2D);
	MakeAction(LookMouseAction, TEXT("IA_LookMouse"), EInputActionValueType::Axis2D);
	MakeAction(LookGamepadAction, TEXT("IA_LookGamepad"), EInputActionValueType::Axis2D);
	MakeAction(BlockAction, TEXT("IA_Block"), EInputActionValueType::Boolean);
	MakeAction(SpecialAttackAction, TEXT("IA_SpecialAttack"), EInputActionValueType::Boolean);
	MakeAction(LockOnReleaseAction, TEXT("IA_LockOnRelease"), EInputActionValueType::Boolean);
	MakeAction(LightAttackAction, TEXT("IA_LightAttack"), EInputActionValueType::Boolean);
	MakeAction(HeavyAttackAction, TEXT("IA_HeavyAttack"), EInputActionValueType::Boolean);
	MakeAction(DodgeAction, TEXT("IA_Dodge"), EInputActionValueType::Boolean);
	MakeAction(InteractAction, TEXT("IA_Interact"), EInputActionValueType::Boolean);
	MakeAction(LockOnAction, TEXT("IA_LockOn"), EInputActionValueType::Boolean);
	MakeAction(HealAction, TEXT("IA_Heal"), EInputActionValueType::Boolean);
	MakeAction(SwitchWeaponAction, TEXT("IA_SwitchWeapon"), EInputActionValueType::Boolean);

	if (DefaultMappingContext)
	{
		return;
	}

	UInputMappingContext* Context = NewObject<UInputMappingContext>(this, TEXT("IMC_DreamDefault"));
	DefaultMappingContext = Context;

	auto Swizzle = [Context]() { return NewObject<UInputModifierSwizzleAxis>(Context); };
	auto Negate = [Context](bool bX, bool bY)
	{
		UInputModifierNegate* Mod = NewObject<UInputModifierNegate>(Context);
		Mod->bX = bX;
		Mod->bY = bY;
		Mod->bZ = false;
		return Mod;
	};
	auto DeadZone = [Context]() { return NewObject<UInputModifierDeadZone>(Context); };

	// Moverse: WASD (Y = adelante) + stick izquierdo
	Context->MapKey(MoveAction, EKeys::D);
	Context->MapKey(MoveAction, EKeys::A).Modifiers.Add(Negate(true, false));
	Context->MapKey(MoveAction, EKeys::W).Modifiers.Add(Swizzle());
	{
		FEnhancedActionKeyMapping& Back = Context->MapKey(MoveAction, EKeys::S);
		Back.Modifiers.Add(Swizzle());
		Back.Modifiers.Add(Negate(true, true));
	}
	Context->MapKey(MoveAction, EKeys::Gamepad_Left2D).Modifiers.Add(DeadZone());

	// Cámara
	Context->MapKey(LookMouseAction, EKeys::Mouse2D);
	Context->MapKey(LookGamepadAction, EKeys::Gamepad_Right2D).Modifiers.Add(DeadZone());

	// Disparadores: pulsar (Tap), mantener (Hold) y pulsado directo (Pressed).
	auto Tap = [Context]()
	{
		UInputTriggerTap* Trigger = NewObject<UInputTriggerTap>(Context);
		Trigger->TapReleaseTimeThreshold = 0.28f;
		return Trigger;
	};
	auto Hold = [Context](float Seconds)
	{
		UInputTriggerHold* Trigger = NewObject<UInputTriggerHold>(Context);
		Trigger->HoldTimeThreshold = Seconds;
		Trigger->bIsOneShot = true;
		return Trigger;
	};
	auto Pressed = [Context]() { return NewObject<UInputTriggerPressed>(Context); };

	// Ataques: con ratón, pulsar = ligero y mantener = pesado. Con mando, RB y RT.
	Context->MapKey(LightAttackAction, EKeys::LeftMouseButton).Triggers.Add(Tap());
	Context->MapKey(LightAttackAction, EKeys::Gamepad_RightShoulder).Triggers.Add(Pressed());
	Context->MapKey(HeavyAttackAction, EKeys::LeftMouseButton).Triggers.Add(Hold(0.28f));
	Context->MapKey(HeavyAttackAction, EKeys::Gamepad_RightTrigger).Triggers.Add(Pressed());

	// Bloquear / parry (mantener)
	Context->MapKey(BlockAction, EKeys::RightMouseButton);
	Context->MapKey(BlockAction, EKeys::Gamepad_LeftShoulder);

	// Ataque especial del arma
	Context->MapKey(SpecialAttackAction, EKeys::SpaceBar).Triggers.Add(Pressed());
	Context->MapKey(SpecialAttackAction, EKeys::Gamepad_LeftTrigger).Triggers.Add(Pressed());

	// Voltereta
	Context->MapKey(DodgeAction, EKeys::LeftShift).Triggers.Add(Pressed());
	Context->MapKey(DodgeAction, EKeys::Gamepad_FaceButton_Right).Triggers.Add(Pressed());

	// Interactuar
	Context->MapKey(InteractAction, EKeys::F).Triggers.Add(Pressed());
	Context->MapKey(InteractAction, EKeys::Gamepad_FaceButton_Bottom).Triggers.Add(Pressed());

	// Fijar objetivo: pulsar fija o cambia de enemigo; mantener lo suelta.
	for (const FKey& Key : { EKeys::Q, EKeys::MiddleMouseButton, EKeys::Gamepad_RightThumbstick })
	{
		Context->MapKey(LockOnAction, Key).Triggers.Add(Tap());
		Context->MapKey(LockOnReleaseAction, Key).Triggers.Add(Hold(0.45f));
	}

	Context->MapKey(HealAction, EKeys::R).Triggers.Add(Pressed());
	Context->MapKey(HealAction, EKeys::Gamepad_FaceButton_Left).Triggers.Add(Pressed());
	Context->MapKey(SwitchWeaponAction, EKeys::Tab).Triggers.Add(Pressed());
	Context->MapKey(SwitchWeaponAction, EKeys::Gamepad_DPad_Right).Triggers.Add(Pressed());
}

void ADreamPlayerCharacter::AddMappingContext()
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !DefaultMappingContext)
	{
		return;
	}
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
	{
		Subsystem->RemoveMappingContext(DefaultMappingContext);
		Subsystem->AddMappingContext(DefaultMappingContext, 0);
	}
}

void ADreamPlayerCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();
	BuildDefaultInputIfNeeded();
	AddMappingContext();

	// Limita cuánto se puede mirar desde arriba: con techos bajos, la cámara alta se mete en el techo.
	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->ViewPitchMin = -42.f;
			PC->PlayerCameraManager->ViewPitchMax = 45.f;
		}
	}
}

void ADreamPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	BuildDefaultInputIfNeeded();

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		return;
	}

	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ADreamPlayerCharacter::Input_Move);
	Input->BindAction(LookMouseAction, ETriggerEvent::Triggered, this, &ADreamPlayerCharacter::Input_LookMouse);
	Input->BindAction(LookGamepadAction, ETriggerEvent::Triggered, this, &ADreamPlayerCharacter::Input_LookGamepad);
	Input->BindAction(LightAttackAction, ETriggerEvent::Triggered, this, &ADreamPlayerCharacter::Input_LightAttack);
	Input->BindAction(HeavyAttackAction, ETriggerEvent::Triggered, this, &ADreamPlayerCharacter::Input_HeavyAttack);
	Input->BindAction(BlockAction, ETriggerEvent::Started, this, &ADreamPlayerCharacter::Input_BlockStart);
	Input->BindAction(BlockAction, ETriggerEvent::Completed, this, &ADreamPlayerCharacter::Input_BlockStop);
	Input->BindAction(BlockAction, ETriggerEvent::Canceled, this, &ADreamPlayerCharacter::Input_BlockStop);
	Input->BindAction(SpecialAttackAction, ETriggerEvent::Triggered, this, &ADreamPlayerCharacter::Input_Special);
	Input->BindAction(DodgeAction, ETriggerEvent::Triggered, this, &ADreamPlayerCharacter::Input_Dodge);
	Input->BindAction(InteractAction, ETriggerEvent::Triggered, this, &ADreamPlayerCharacter::Input_Interact);
	Input->BindAction(LockOnAction, ETriggerEvent::Triggered, this, &ADreamPlayerCharacter::Input_LockOn);
	Input->BindAction(LockOnReleaseAction, ETriggerEvent::Triggered, this, &ADreamPlayerCharacter::Input_LockOnRelease);
	Input->BindAction(HealAction, ETriggerEvent::Triggered, this, &ADreamPlayerCharacter::Input_Heal);
	Input->BindAction(SwitchWeaponAction, ETriggerEvent::Triggered, this, &ADreamPlayerCharacter::Input_SwitchWeapon);
}

void ADreamPlayerCharacter::Input_Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (Axis.IsNearlyZero() || !Controller || bFallingIntoHole || bDodgeMoving || bIsClimbing || IsStunned())
	{
		return; // mientras rueda manda la voltereta; al acabar el desplazamiento ya se puede andar
	}
	if (bIsAtNightLight)
	{
		LeaveNightLight();
	}

	const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FVector Forward = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector Right = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
	AddMovementInput(Forward, Axis.Y);
	AddMovementInput(Right, Axis.X);
}

void ADreamPlayerCharacter::Input_LookMouse(const FInputActionValue& Value)
{
	if (LockOnTarget.IsValid())
	{
		return; // la cámara la lleva el objetivo fijado
	}
	const FVector2D Axis = Value.Get<FVector2D>() * MouseSensitivity;
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(bInvertLookY ? Axis.Y : -Axis.Y);
}

void ADreamPlayerCharacter::Input_LookGamepad(const FInputActionValue& Value)
{
	if (LockOnTarget.IsValid())
	{
		return;
	}
	const UWorld* World = GetWorld();
	const float Delta = World ? World->GetDeltaSeconds() : 0.016f;
	const FVector2D Axis = Value.Get<FVector2D>() * GamepadLookRate * Delta;
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(bInvertLookY ? Axis.Y : -Axis.Y);
}

void ADreamPlayerCharacter::Input_LightAttack()
{
	RequestAction(EDreamBufferedAction::Light);
}

void ADreamPlayerCharacter::Input_HeavyAttack()
{
	RequestAction(EDreamBufferedAction::Heavy);
}

void ADreamPlayerCharacter::Input_Dodge()
{
	RequestAction(EDreamBufferedAction::Dodge);
}

bool ADreamPlayerCharacter::ExecuteAction(EDreamBufferedAction Action)
{
	switch (Action)
	{
	case EDreamBufferedAction::Light:
		if (TryAttack(false)) { ++Counters.LightAttacks; return true; }
		return false;
	case EDreamBufferedAction::Heavy:
		if (TryAttack(true)) { ++Counters.HeavyAttacks; return true; }
		return false;
	case EDreamBufferedAction::Dodge:
		return TryDodge();
	case EDreamBufferedAction::Special:
		return TrySpecialAttack();
	default:
		return false;
	}
}

void ADreamPlayerCharacter::RequestAction(EDreamBufferedAction Action)
{
	if (bIsAtNightLight) { LeaveNightLight(); }
	if (ExecuteAction(Action))
	{
		BufferedAction = EDreamBufferedAction::None;
		return;
	}
	// Ocupado (atacando o rodando): se guarda y sale en cuanto se pueda, como en los soulslike.
	if (IsBusy() && !IsDead())
	{
		BufferedAction = Action;
		BufferedActionTime = GetWorld()->GetTimeSeconds();
	}
}

void ADreamPlayerCharacter::TickInputBuffer()
{
	if (BufferedAction == EDreamBufferedAction::None || IsBusy())
	{
		return;
	}
	const EDreamBufferedAction Action = BufferedAction;
	BufferedAction = EDreamBufferedAction::None;
	if (GetWorld()->GetTimeSeconds() - BufferedActionTime <= InputBufferTime)
	{
		ExecuteAction(Action);
	}
}

void ADreamPlayerCharacter::Input_Interact()
{
	TryInteract();
}

void ADreamPlayerCharacter::Input_LockOn()
{
	ToggleLockOn();
}

void ADreamPlayerCharacter::Input_LockOnRelease()
{
	ReleaseLockOn();
}

void ADreamPlayerCharacter::Input_BlockStart()
{
	if (bIsAtNightLight) { LeaveNightLight(); }
	StartBlocking();
}

void ADreamPlayerCharacter::Input_BlockStop()
{
	StopBlocking();
}

void ADreamPlayerCharacter::Input_Special()
{
	RequestAction(EDreamBufferedAction::Special);
}

void ADreamPlayerCharacter::Input_Heal()
{
	if (bIsAtNightLight) { LeaveNightLight(); }
	TryUseEyeDrops();
}

void ADreamPlayerCharacter::Input_SwitchWeapon()
{
	CycleWeapon();
}

// --- Gotas para los ojos y armas ----------------------------------------------------

bool ADreamPlayerCharacter::TryUseEyeDrops()
{
	if (IsDead() || IsBusy() || bIsDrinking || bFallingIntoHole || EyeDropCharges <= 0)
	{
		return false;
	}
	if (Attributes->GetHealth() >= Attributes->GetMaxHealth())
	{
		return false;
	}

	--EyeDropCharges;
	bIsDrinking = true;
	bIsAttacking = true; // bloquea atacar y esquivar mientras bebe
	Attributes->Heal(Attributes->GetMaxHealth() * EyeDropHealFraction);
	PlayDreamAnim(EDreamAnim::Drink, EyeDropUseDuration, false, false, true, 0.1f, 0.15f);
	OnUsedEyeDrops();

	GetWorldTimerManager().SetTimer(DrinkTimer, this, &ADreamPlayerCharacter::FinishDrinking, EyeDropUseDuration, false);
	return true;
}

void ADreamPlayerCharacter::FinishDrinking()
{
	bIsDrinking = false;
	bIsAttacking = false;
}

void ADreamPlayerCharacter::EquipPajama(UDreamPajamaData* NewPajama)
{
	EquippedPajama = NewPajama;

	// Reducción de daño, postura, resistencia al empuje, efectos y peso del pijama: los aplica la build.
	Build->RefreshDerivedStats();

	if (NewPajama && !(GetMesh() && GetMesh()->GetSkeletalMeshAsset()))
	{
		PlaceholderColor = NewPajama->PlaceholderTint;
		RefreshPlaceholderColor();
	}
}

void ADreamPlayerCharacter::EquipWeapon(UDreamWeaponData* NewWeapon)
{
	Super::EquipWeapon(NewWeapon);
	if (Build)
	{
		// Cambia la carga (un arma nueva en la mano) y los golpes para cargar el especial.
		Build->RefreshDerivedStats();
		SpecialCharge = FMath::Min(SpecialCharge, GetSpecialChargeMax());
	}
}

FDreamOutgoingHit ADreamPlayerCharacter::BuildAttackHit(bool bHeavy) const
{
	return Build->ComputeWeaponHit(EquippedWeapon, bHeavy, Attributes->Stats);
}

float ADreamPlayerCharacter::GetAttackStaminaCost(bool bHeavy) const
{
	return Super::GetAttackStaminaCost(bHeavy) * Build->GetStaminaCostMultiplier();
}

float ADreamPlayerCharacter::GetAttackLucidityCost(bool bHeavy) const
{
	return Super::GetAttackLucidityCost(bHeavy) * Build->GetLucidityCostMultiplier();
}

float ADreamPlayerCharacter::GetAttackSpeedMultiplier() const
{
	return Build->GetAttackSpeed(EquippedWeapon);
}

void ADreamPlayerCharacter::CycleWeapon()
{
	if (IsBusy() || WeaponSlots.Num() == 0)
	{
		return;
	}
	const int32 Current = WeaponSlots.IndexOfByKey(EquippedWeapon);
	const int32 Next = (Current + 1) % WeaponSlots.Num();
	EquipWeapon(WeaponSlots[Next]);
}

// --- Tick --------------------------------------------------------------------

void ADreamPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Guarda una posición segura con algo de retraso para dejar la mancha de
	// realidad lejos del borde si caemos a un agujero.
	if (!IsDead() && !bFallingIntoHole && GetCharacterMovement()->IsMovingOnGround())
	{
		SafeLocationTimer += DeltaSeconds;
		if (SafeLocationTimer >= 0.75f)
		{
			SafeLocationTimer = 0.f;
			LastSafeLocation = SafeLocationCandidate;
			SafeLocationCandidate = GetActorLocation();
		}
	}

	TickCameraShake();

	// Si la cámara se mete en Kroker (huecos estrechos, la escalera), se oculta su malla para no ver el interior.
	if (FollowCamera && GetMesh())
	{
		const float HeadZ = GetActorLocation().Z + GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * 0.6f;
		const FVector CamLoc = FollowCamera->GetComponentLocation();
		const float CamDist2D = FVector::Dist2D(CamLoc, GetActorLocation());
		const bool bCameraInside = CamDist2D < GetCapsuleComponent()->GetScaledCapsuleRadius() + 18.f && FMath::Abs(CamLoc.Z - HeadZ) < 60.f;
		if (bCameraInside != GetMesh()->bOwnerNoSee)
		{
			GetMesh()->SetOwnerNoSee(bCameraInside);
		}
	}
	TickDodge(DeltaSeconds);
	TickSpecial(DeltaSeconds);
	TickInputBuffer();
	UpdateLockOn(DeltaSeconds);
}

void ADreamPlayerCharacter::NotifyRiposteLanded()
{
	AddCameraShake(9.f, 0.35f);
	OnRiposte();
}

// --- Sacudida de cámara ------------------------------------------------------------

void ADreamPlayerCharacter::AddCameraShake(float Strength, float Duration)
{
	// Se queda con la más fuerte de las que estén sonando.
	const float CurrentStrength = ShakeDuration > 0.f ? ShakeStrength * (ShakeTimeLeft / ShakeDuration) : 0.f;
	if (Strength * CameraShakeScale < CurrentStrength)
	{
		return;
	}
	ShakeStrength = Strength * CameraShakeScale;
	ShakeDuration = FMath::Max(Duration, 0.01f);
	ShakeTimeLeft = ShakeDuration;
}

void ADreamPlayerCharacter::TickCameraShake()
{
	if (!FollowCamera)
	{
		return;
	}
	// Tiempo real del mundo: la sacudida sigue durante el hitstop (que congela al personaje).
	const float RealDelta = GetWorld()->GetDeltaSeconds();
	if (ShakeTimeLeft <= 0.f)
	{
		if (!FollowCamera->GetRelativeLocation().IsNearlyZero())
		{
			FollowCamera->SetRelativeLocation(FVector::ZeroVector);
		}
		return;
	}
	ShakeTimeLeft = FMath::Max(ShakeTimeLeft - RealDelta, 0.f);
	const float Alpha = ShakeTimeLeft / ShakeDuration;
	const float Amplitude = ShakeStrength * Alpha * Alpha;
	const float T = GetWorld()->GetRealTimeSeconds() * 38.f;
	FollowCamera->SetRelativeLocation(FVector(0.f,
		FMath::PerlinNoise1D(T) * Amplitude,
		FMath::PerlinNoise1D(T + 71.3f) * Amplitude));
}

// --- Realidad fragmentada --------------------------------------------------

void ADreamPlayerCharacter::AddReality(int32 Amount)
{
	if (Amount <= 0)
	{
		return;
	}
	FragmentedReality += Amount;
	OnRealityChanged.Broadcast(FragmentedReality);
}

bool ADreamPlayerCharacter::SpendReality(int32 Amount)
{
	if (Amount < 0 || FragmentedReality < Amount)
	{
		return false;
	}
	FragmentedReality -= Amount;
	OnRealityChanged.Broadcast(FragmentedReality);
	return true;
}

void ADreamPlayerCharacter::ClearDroppedReality(ADreamRealityPickup* Pickup)
{
	if (DroppedReality.Get() == Pickup)
	{
		DroppedReality.Reset();
	}
}

// --- Descanso y nivel --------------------------------------------------------

void ADreamPlayerCharacter::SitAtNightLight(ADreamNightLight* NightLight)
{
	if (!NightLight || IsDead())
	{
		return;
	}

	SetLockOnTarget(nullptr);
	bIsAtNightLight = true;
	LastNightLight = NightLight;
	// Se sienta en el suelo junto a la lucecita y se queda ahí respirando.
	GetCharacterMovement()->StopMovementImmediately();
	if (!PlayDreamAnim(EDreamAnim::SitDown, -1.f, false, false, false, 0.15f, 0.15f, EDreamAnim::SitIdle))
	{
		PlayDreamAnim(EDreamAnim::SitIdle, -1.f, true, false, false, 0.3f);
	}
	OnSatAtNightLight(NightLight);
}

bool ADreamPlayerCharacter::RestAtNightLight()
{
	ADreamNightLight* NightLight = LastNightLight.Get();
	if (!bIsAtNightLight || !NightLight || IsDead())
	{
		return false;
	}

	RespawnTransform = NightLight->GetRespawnTransform();
	RespawnNightLight = NightLight;
	Attributes->RestoreAll();
	EyeDropCharges = bHasEyeDrops ? MaxEyeDropCharges : 0;

	if (ADreamingGameMode* GM = GetWorld()->GetAuthGameMode<ADreamingGameMode>())
	{
		GM->ResetWorld();
	}

	OnRested(NightLight);
	UDreamSaveSubsystem::RequestAutosave(this);
	return true;
}

void ADreamPlayerCharacter::LeaveNightLight()
{
	if (!bIsAtNightLight)
	{
		return;
	}
	bIsAtNightLight = false;
	if (!PlayDreamAnim(EDreamAnim::StandUp, 0.5f, false, false, false, 0.08f, 0.15f))
	{
		if (UDreamAnimInstance* Anim = GetDreamAnim())
		{
			Anim->StopAction(0.25f);
		}
	}
	if (ADreamNightLight* Light = LastNightLight.Get())
	{
		Light->SetCatPresent(false);
	}
	OnLeftNightLight();
}

int32 ADreamPlayerCharacter::GetNextLevelCost() const
{
	return UDreamAttributeComponent::GetLevelUpCost(Attributes->Level);
}

bool ADreamPlayerCharacter::TryLevelUp(EDreamStat Stat)
{
	if (!bIsAtNightLight || !Attributes->CanRaiseStat(Stat))
	{
		return false;
	}
	if (!SpendReality(GetNextLevelCost()))
	{
		return false;
	}
	Attributes->RaiseStat(Stat);
	Attributes->RestoreAll();
	return true;
}

bool ADreamPlayerCharacter::TryConfirmLevelUp(const FDreamStatBlock& NewStats)
{
	if (!bIsAtNightLight)
	{
		return false;
	}
	const int32 Points = Attributes->CountAllocatedPoints(NewStats);
	if (Points <= 0)
	{
		return false;
	}
	const int32 Cost = UDreamAttributeComponent::GetCostForLevels(Attributes->Level, Points);
	if (!SpendReality(Cost))
	{
		return false;
	}
	Attributes->ApplyStatAllocation(NewStats);
	Attributes->RestoreAll();

	// La primera vez que sube de nivel, el gato le regala las gotas para los ojos.
	GrantEyeDrops();
	UDreamSaveSubsystem::RequestAutosave(this);
	return true;
}

void ADreamPlayerCharacter::GrantEyeDrops()
{
	if (bHasEyeDrops)
	{
		return;
	}
	bHasEyeDrops = true;
	EyeDropCharges = MaxEyeDropCharges;
	OnReceivedEyeDrops();
}

// --- Esquiva -----------------------------------------------------------------

bool ADreamPlayerCharacter::TryDodge()
{
	if (IsDead() || IsBusy() || bFallingIntoHole || bIsClimbing || GetCharacterMovement()->IsFalling())
	{
		return false;
	}
	if (!Attributes->ConsumeStamina(DodgeStaminaCost))
	{
		return false;
	}
	StopBlocking();

	// Rueda hacia donde apunta el stick/WASD; si no hay input, paso atrás.
	FVector Direction = GetLastMovementInputVector().GetSafeNormal2D();
	const bool bRoll = !Direction.IsNearlyZero();
	if (!bRoll)
	{
		Direction = -GetActorForwardVector().GetSafeNormal2D();
	}
	else
	{
		SetActorRotation(Direction.Rotation());
	}

	bIsDodging = true;
	bDodgeMoving = true;
	++Counters.Dodges;
	DodgeDirection = Direction;
	DodgeElapsed = 0.f;
	DodgeTravel = bRoll ? DodgeDistance : BackstepDistance;

	// Sin fricción mientras rueda: el desplazamiento lo marca TickDodge, no se lo come el suelo.
	UCharacterMovementComponent* Move = GetCharacterMovement();
	SavedGroundFriction = Move->GroundFriction;
	SavedBrakingDeceleration = Move->BrakingDecelerationWalking;
	Move->GroundFriction = 0.f;
	Move->BrakingDecelerationWalking = 0.f;

	// Frames de invulnerabilidad desde el primer instante.
	bDodgeInvulnerable = true;
	Attributes->bInvulnerable = true;

	if (DodgeMontage)
	{
		PlayAnimMontage(DodgeMontage);
	}
	else
	{
		// Voltereta hacia donde va, o saltito atrás si no hay dirección.
		// La animación dura lo que el desplazamiento más un pelín, y sale rápido para enlazar con la carrera.
		PlayDreamAnim(bRoll ? EDreamAnim::Roll : EDreamAnim::Backstep, DodgeMoveTime + 0.08f, false, false, false, 0.04f, 0.1f);
	}
	OnDodged();

	FTimerManager& Timers = GetWorldTimerManager();
	Timers.SetTimer(InvulnerabilityTimer, this, &ADreamPlayerCharacter::EndInvulnerability, DodgeInvulnerability, false);
	Timers.SetTimer(DodgeTimer, this, &ADreamPlayerCharacter::FinishDodge, DodgeDuration, false);
	return true;
}

void ADreamPlayerCharacter::TickDodge(float DeltaSeconds)
{
	if (!bDodgeMoving)
	{
		return;
	}
	DodgeElapsed += DeltaSeconds;

	const float MoveTime = FMath::Max(DodgeMoveTime, 0.05f);
	if (DodgeElapsed >= MoveTime)
	{
		EndDodgeMovement();
		return;
	}

	// Sale rápido y va frenando hasta más o menos la velocidad de correr, para enlazar sin pararse:
	// v(t) = v0 * (1 - 0.6 t/T)  ->  recorre v0 * T * 0.7 = DodgeTravel.
	const float Alpha = DodgeElapsed / MoveTime;
	const float StartSpeed = DodgeTravel / (0.7f * MoveTime);
	const float Speed = StartSpeed * (1.f - 0.6f * Alpha);
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->Velocity.X = DodgeDirection.X * Speed;
	Move->Velocity.Y = DodgeDirection.Y * Speed;
}

void ADreamPlayerCharacter::EndDodgeMovement()
{
	if (!bDodgeMoving)
	{
		return;
	}
	bDodgeMoving = false;

	// Vuelve la fricción normal. Si se está pulsando una dirección, sigue corriendo con la inercia;
	// si no, frena con suavidad. En ningún caso se queda clavado.
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->GroundFriction = SavedGroundFriction;
	Move->BrakingDecelerationWalking = SavedBrakingDeceleration;
	const FVector Planar(Move->Velocity.X, Move->Velocity.Y, 0.f);
	const float MaxSpeed = Move->GetMaxSpeed();
	if (Planar.Size() > MaxSpeed)
	{
		const FVector Clamped = Planar.GetSafeNormal() * MaxSpeed;
		Move->Velocity.X = Clamped.X;
		Move->Velocity.Y = Clamped.Y;
	}
}

void ADreamPlayerCharacter::FinishDodge()
{
	EndDodgeMovement();
	bIsDodging = false;
}

void ADreamPlayerCharacter::EndInvulnerability()
{
	bDodgeInvulnerable = false;
	Attributes->bInvulnerable = false;
}

// --- Bloqueo y parry -------------------------------------------------------------

void ADreamPlayerCharacter::StartBlocking()
{
	if (bIsBlocking || bGuardBroken || IsDead() || IsBusy() || bFallingIntoHole || bIsClimbing)
	{
		return;
	}
	bIsBlocking = true;
	++Counters.Blocks;
	BlockStartTime = GetWorld()->GetTimeSeconds();
	PlayDreamAnim(EDreamAnim::BlockIdle, -1.f, true, false, true, 0.08f, 0.12f);

	UCharacterMovementComponent* Move = GetCharacterMovement();
	SavedMaxWalkSpeed = Move->MaxWalkSpeed;
	Move->MaxWalkSpeed = SavedMaxWalkSpeed * BlockMoveSpeedMultiplier;
	// Bloqueando, Kroker mira hacia donde mira la cámara (o al objetivo) y anda de lado, sin girarse.
	Move->bOrientRotationToMovement = false;
	Move->bUseControllerDesiredRotation = true;
}

void ADreamPlayerCharacter::StopBlocking()
{
	if (!bIsBlocking)
	{
		return;
	}
	bIsBlocking = false;
	if (UDreamAnimInstance* Anim = GetDreamAnim())
	{
		if (Anim->IsPlayingAction(EDreamAnim::BlockIdle))
		{
			Anim->StopAction(0.12f);
		}
	}
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = SavedMaxWalkSpeed;
	Move->bOrientRotationToMovement = !LockOnTarget.IsValid();
	Move->bUseControllerDesiredRotation = LockOnTarget.IsValid();
}

void ADreamPlayerCharacter::EndGuardBreak()
{
	bGuardBroken = false;
}

void ADreamPlayerCharacter::ReceiveDreamHit(float Damage, float PoiseDamage, FVector Direction, float KnockbackForce, AActor* HitInstigator)
{
	if (IsDead() || bFallingIntoHole || Attributes->bInvulnerable)
	{
		return; // incluye los frames de invulnerabilidad de la voltereta
	}

	// Solo se bloquea lo que viene de delante. Direction apunta del atacante hacia nosotros.
	const bool bFromFront = FVector::DotProduct(GetActorForwardVector().GetSafeNormal2D(), -Direction.GetSafeNormal2D()) > 0.2f;
	if (!bIsBlocking || !bFromFront)
	{
		const float HealthBefore = Attributes->GetHealth();
		Super::ReceiveDreamHit(Damage, PoiseDamage, Direction, KnockbackForce, HitInstigator);
		const float Taken = HealthBefore - Attributes->GetHealth();
		if (Taken > 0.f)
		{
			AddCameraShake(FMath::Clamp(3.f + Taken * 0.08f, 3.f, 10.f), 0.25f);
		}
		return;
	}

	// Parry: bloquear justo antes del golpe. No hace daño y deja al atacante sin postura.
	ADreamCharacterBase* Attacker = Cast<ADreamCharacterBase>(HitInstigator);
	const bool bParry = GetWorld()->GetTimeSeconds() - BlockStartTime <= ParryWindow;
	if (bParry)
	{
		if (Attacker && !Attacker->IsDead())
		{
			Attacker->Attributes->ApplyPoiseDamage(Attacker->Attributes->MaxPoise + 1000.f);
			Attacker->ApplyStun(Attacker->PoiseBreakStunDuration + 0.5f);
			Attacker->RiposteOpenUntil = GetWorld()->GetTimeSeconds() + RiposteWindow;
			Attacker->ApplyKnockback(-Direction, 350.f);
			Attacker->ApplyHitStop(0.14f);
		}
		ApplyHitStop(0.14f);
		AddCameraShake(6.f, 0.25f);
		++Counters.Parries;
		PlayDreamAnim(EDreamAnim::Parry, -1.f, false, false, true, 0.04f, 0.15f);
		OnParried(Attacker);
		return;
	}

	// Bloqueo normal: para parte del daño a cambio de estamina.
	const float Reduction = Build->GetBlockReduction(EquippedWeapon);
	const float Blocked = Damage * Reduction;
	const bool bGuardHolds = Attributes->ConsumeStamina(Blocked * BlockStaminaPerDamage);
	if (!bGuardHolds)
	{
		// Guardia rota: entra el golpe entero y un rato sin poder bloquear.
		StopBlocking();
		bGuardBroken = true;
		GetWorldTimerManager().SetTimer(GuardBreakTimer, this, &ADreamPlayerCharacter::EndGuardBreak, GuardBreakDuration, false);
		OnBlockedHit(0.f, true);
		Super::ReceiveDreamHit(Damage, PoiseDamage, Direction, KnockbackForce, HitInstigator);
		return;
	}
	OnBlockedHit(Blocked, false);
	AddCameraShake(2.5f, 0.15f);
	Super::ReceiveDreamHit(Damage - Blocked, PoiseDamage * 0.3f, Direction, KnockbackForce * 0.3f, HitInstigator);
}

// --- Ataque especial --------------------------------------------------------------

int32 ADreamPlayerCharacter::GetSpecialChargeMax() const
{
	return Build ? Build->GetSpecialChargeHits(EquippedWeapon) : (EquippedWeapon ? FMath::Max(EquippedWeapon->SpecialChargeHits, 1) : 0);
}

void ADreamPlayerCharacter::NotifyHitLanded(ADreamCharacterBase* Target)
{
	if (bPerformingSpecial || !EquippedWeapon)
	{
		return; // el especial no se recarga a sí mismo
	}
	SpecialCharge = FMath::Min(SpecialCharge + 1, GetSpecialChargeMax());
	AddCameraShake(2.f, 0.12f);
}

bool ADreamPlayerCharacter::TrySpecialAttack()
{
	const UDreamWeaponData* Weapon = EquippedWeapon;
	if (!Weapon || !IsSpecialReady() || IsDead() || IsBusy() || bFallingIntoHole || bIsClimbing || GetCharacterMovement()->IsFalling())
	{
		return false;
	}
	StopBlocking();

	SpecialCharge = 0;
	bPerformingSpecial = true;
	bIsAttacking = true;

	// Encara al objetivo fijado, si lo hay.
	if (const ADreamCharacterBase* Target = LockOnTarget.Get())
	{
		const FVector ToTarget = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		if (!ToTarget.IsNearlyZero())
		{
			SetActorRotation(ToTarget.Rotation());
		}
	}

	++Counters.Specials;
	PlaySpecialAnimation(Weapon);
	OnSpecialAttack(Weapon->SpecialAttack);

	FTimerManager& Timers = GetWorldTimerManager();
	Timers.SetTimer(SpecialHitTimer, this, &ADreamPlayerCharacter::ExecuteSpecial, FMath::Max(Weapon->SpecialHitDelay, 0.01f), false);
	Timers.SetTimer(SpecialRecoveryTimer, this, &ADreamPlayerCharacter::FinishSpecial, FMath::Max(Weapon->SpecialRecovery, Weapon->SpecialHitDelay + 0.05f), false);
	return true;
}

void ADreamPlayerCharacter::ExecuteSpecial()
{
	UWorld* World = GetWorld();
	const UDreamWeaponData* Weapon = EquippedWeapon;
	if (!World || !Weapon || IsDead())
	{
		return;
	}

	// Daño de energía y mágico del especial, con mejora, cera, pegatinas y stats.
	const FDreamOutgoingHit Hit = Build->ComputeSpecialHit(Weapon, Attributes->Stats);
	const FVector Origin = GetActorLocation();
	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();

	switch (Weapon->SpecialAttack)
	{
	case EDreamSpecialAttack::Sweep:
	case EDreamSpecialAttack::Slam:
	{
		// Barrido (en arco delante) o golpe en el suelo (alrededor): empuja a todos hacia fuera.
		const float HalfArcCos = FMath::Cos(FMath::DegreesToRadians(Weapon->SpecialArcDegrees * 0.5f));
		const bool bAround = Weapon->SpecialAttack == EDreamSpecialAttack::Slam || Weapon->SpecialArcDegrees >= 359.f;

		TArray<FOverlapResult> Overlaps;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(DreamSpecial), false, this);
		World->OverlapMultiByChannel(Overlaps, Origin, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(Weapon->SpecialRadius), Params);

		TSet<ADreamCharacterBase*> AlreadyHit;
		for (const FOverlapResult& Overlap : Overlaps)
		{
			ADreamCharacterBase* Target = Cast<ADreamCharacterBase>(Overlap.GetActor());
			if (!Target || AlreadyHit.Contains(Target) || !IsHostileTo(Target) || Target->IsDead())
			{
				continue;
			}
			const FVector ToTarget = (Target->GetActorLocation() - Origin).GetSafeNormal2D();
			if (!bAround && FVector::DotProduct(Forward, ToTarget) < HalfArcCos)
			{
				continue;
			}
			AlreadyHit.Add(Target);
			Target->ReceiveDreamHit(Hit.ResolveDamageAgainst(Target), Hit.PoiseDamage, ToTarget, Hit.Knockback, this);
			if (Hit.LucidityOnHit > 0.f)
			{
				Attributes->RestoreLucidity(Hit.LucidityOnHit);
			}
			Target->ApplyHitStop(0.12f);
		}
		AddCameraShake(AlreadyHit.Num() > 0 ? 7.f : 3.f, 0.3f);
		break;
	}
	case EDreamSpecialAttack::Volley:
	case EDreamSpecialAttack::BigShot:
	{
		if (!Weapon->ProjectileClass)
		{
			break;
		}
		const int32 Count = Weapon->SpecialAttack == EDreamSpecialAttack::Volley ? FMath::Max(Weapon->SpecialProjectiles, 1) : 1;
		const float Spread = Count > 1 ? Weapon->SpecialArcDegrees : 0.f;

		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.Instigator = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		for (int32 Index = 0; Index < Count; ++Index)
		{
			const float Yaw = Count > 1 ? -Spread * 0.5f + Spread * Index / (Count - 1) : 0.f;
			const FRotator ShotRotation = GetActorRotation() + FRotator(0.f, Yaw, 0.f);
			const FVector SpawnLocation = Origin + ShotRotation.Vector() * 80.f + FVector(0.f, 0.f, 40.f);
			if (ADreamProjectile* Projectile = World->SpawnActor<ADreamProjectile>(Weapon->ProjectileClass, SpawnLocation, ShotRotation, SpawnParams))
			{
				Projectile->InitTypedHit(Hit);
				Projectile->ApplyWeaponShape(Weapon->ProjectileSpeed, Weapon->ProjectileScale);
				if (Weapon->SpecialAttack == EDreamSpecialAttack::BigShot)
				{
					Projectile->SetActorScale3D(Projectile->GetActorScale3D() * 2.5f);
				}
			}
		}
		break;
	}
	}
}

void ADreamPlayerCharacter::PlaySpecialAnimation(const UDreamWeaponData* Weapon)
{
	const float Duration = FMath::Max(Weapon->SpecialRecovery, Weapon->SpecialHitDelay + 0.05f);
	switch (Weapon->SpecialAttack)
	{
	case EDreamSpecialAttack::Sweep:
		// Barrido con el bate: si no hay animación propia, el golpe normal (que sí mueve el bate)
		// más una vuelta entera del cuerpo justo cuando el golpe impacta.
		if (!PlayDreamAnim(EDreamAnim::SpecialSweep, Duration, false, false, false, 0.05f, 0.15f))
		{
			PlayDreamAnim(EDreamAnim::AttackLight, Weapon->SpecialHitDelay + 0.25f, false, false, false, 0.05f, 0.15f);
			SpecialSpinDelay = FMath::Max(Weapon->SpecialHitDelay - 0.18f, 0.f);
			SpecialSpinLeft = 360.f;
		}
		break;
	case EDreamSpecialAttack::Slam:
		if (!PlayDreamAnim(EDreamAnim::SpecialSlam, Duration, false, false, false, 0.05f, 0.15f))
		{
			PlayDreamAnim(EDreamAnim::AttackHeavy, Duration, false, false, false, 0.05f, 0.15f);
		}
		break;
	default:
		if (!PlayDreamAnim(EDreamAnim::SpecialCast, Duration, false, false, false, 0.05f, 0.15f))
		{
			PlayDreamAnim(EDreamAnim::CastHeavy, Duration, false, false, false, 0.05f, 0.15f);
		}
		break;
	}
}

void ADreamPlayerCharacter::TickSpecial(float DeltaSeconds)
{
	if (SpecialSpinLeft <= 0.f)
	{
		return;
	}
	if (SpecialSpinDelay > 0.f)
	{
		SpecialSpinDelay -= DeltaSeconds;
		return;
	}
	// Durante la vuelta nada más gira al personaje.
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = false;
	Move->bUseControllerDesiredRotation = false;

	// Una vuelta completa en ~0,3 s.
	const float Step = FMath::Min(SpecialSpinLeft, 1200.f * DeltaSeconds);
	SpecialSpinLeft -= Step;
	AddActorWorldRotation(FRotator(0.f, Step, 0.f));
}

void ADreamPlayerCharacter::FinishSpecial()
{
	SpecialSpinLeft = 0.f;
	GetCharacterMovement()->bOrientRotationToMovement = !LockOnTarget.IsValid() && !bIsBlocking;
	GetCharacterMovement()->bUseControllerDesiredRotation = LockOnTarget.IsValid() || bIsBlocking;
	bPerformingSpecial = false;
	bIsAttacking = false;
}

// --- Escaleras de mano --------------------------------------------------------------

void ADreamPlayerCharacter::SetClimbing(bool bClimbing)
{
	bIsClimbing = bClimbing;
	if (bClimbing)
	{
		++Counters.Climbs;
		StopBlocking();
		SetLockOnTarget(nullptr);
	}
}

// --- Fijar objetivo -----------------------------------------------------------

ADreamCharacterBase* ADreamPlayerCharacter::FindLockOnCandidate() const
{
	UWorld* World = GetWorld();
	if (!World || !Controller)
	{
		return nullptr;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DreamLockOn), false, this);
	World->OverlapMultiByChannel(Overlaps, GetActorLocation(), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(LockOnRange), Params);

	const FVector ViewDir = Controller->GetControlRotation().Vector().GetSafeNormal2D();
	ADreamCharacterBase* Best = nullptr;
	float BestScore = -1.f;

	for (const FOverlapResult& Overlap : Overlaps)
	{
		ADreamCharacterBase* Candidate = Cast<ADreamCharacterBase>(Overlap.GetActor());
		if (!Candidate || Candidate->IsDead() || Candidate->IsFallingIntoHole() || !IsHostileTo(Candidate))
		{
			continue;
		}
		const FVector ToCandidate = Candidate->GetActorLocation() - GetActorLocation();
		const float Facing = FVector::DotProduct(ViewDir, ToCandidate.GetSafeNormal2D());
		if (Facing < 0.3f)
		{
			continue; // solo lo que está más o menos delante de la cámara
		}
		// Prioriza lo centrado en pantalla y, a igualdad, lo cercano.
		const float Score = Facing * 2.f - ToCandidate.Size() / LockOnRange;
		if (Score > BestScore)
		{
			BestScore = Score;
			Best = Candidate;
		}
	}
	return Best;
}

void ADreamPlayerCharacter::ToggleLockOn()
{
	if (LockOnTarget.IsValid())
	{
		// Con varios enemigos cerca, pasa al siguiente; si solo está este, lo suelta.
		SetLockOnTarget(FindNextLockOnTarget());
	}
	else
	{
		SetLockOnTarget(FindLockOnCandidate());
	}
	if (LockOnTarget.IsValid())
	{
		++Counters.LockOns;
	}
}

void ADreamPlayerCharacter::ReleaseLockOn()
{
	SetLockOnTarget(nullptr);
}

ADreamCharacterBase* ADreamPlayerCharacter::FindNextLockOnTarget() const
{
	const ADreamCharacterBase* Current = LockOnTarget.Get();
	UWorld* World = GetWorld();
	if (!World || !Current)
	{
		return nullptr;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DreamLockOnCycle), false, this);
	World->OverlapMultiByChannel(Overlaps, GetActorLocation(), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(LockOnRange), Params);

	// Ordena a los enemigos por ángulo alrededor de Kroker, empezando desde el actual hacia la derecha.
	const float CurrentYaw = (Current->GetActorLocation() - GetActorLocation()).Rotation().Yaw;
	ADreamCharacterBase* Best = nullptr;
	float BestDelta = TNumericLimits<float>::Max();
	TSet<const AActor*> Seen;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		ADreamCharacterBase* Candidate = Cast<ADreamCharacterBase>(Overlap.GetActor());
		if (!Candidate || Candidate == Current || Seen.Contains(Candidate) || Candidate->IsDead() || Candidate->IsFallingIntoHole() || !IsHostileTo(Candidate))
		{
			continue;
		}
		Seen.Add(Candidate);
		const float Yaw = (Candidate->GetActorLocation() - GetActorLocation()).Rotation().Yaw;
		float Delta = FRotator::NormalizeAxis(Yaw - CurrentYaw);
		if (Delta <= 0.f)
		{
			Delta += 360.f;
		}
		if (Delta < BestDelta)
		{
			BestDelta = Delta;
			Best = Candidate;
		}
	}
	return Best;
}

void ADreamPlayerCharacter::SetLockOnTarget(ADreamCharacterBase* NewTarget)
{
	LockOnTarget = NewTarget;
	const bool bLocked = NewTarget != nullptr;

	// Fijado: el personaje encara al objetivo y se mueve en círculos a su alrededor.
	GetCharacterMovement()->bOrientRotationToMovement = !bLocked && !bIsBlocking;
	GetCharacterMovement()->bUseControllerDesiredRotation = bLocked || bIsBlocking;
}

void ADreamPlayerCharacter::UpdateLockOn(float DeltaSeconds)
{
	ADreamCharacterBase* Target = LockOnTarget.Get();
	if (!Target)
	{
		if (!GetCharacterMovement()->bOrientRotationToMovement && !bIsBlocking)
		{
			SetLockOnTarget(nullptr);
		}
		return;
	}

	const float Distance = FVector::Dist(Target->GetActorLocation(), GetActorLocation());
	if (Target->IsDead() || Target->IsFallingIntoHole() || Distance > LockOnRange * 1.2f || IsDead())
	{
		// Si lo hemos vencido, pasa solo al siguiente enemigo que haya delante (como en los soulslike).
		const bool bDefeated = !IsDead() && (Target->IsDead() || Target->IsFallingIntoHole());
		LockOnTarget = nullptr;
		SetLockOnTarget(bDefeated ? FindLockOnCandidate() : nullptr);
		return;
	}

	if (Controller)
	{
		const FVector LookFrom = FollowCamera->GetComponentLocation();
		const FVector LookAt = Target->GetActorLocation() - FVector(0.f, 0.f, 40.f);
		FRotator Desired = (LookAt - LookFrom).Rotation();
		Desired.Pitch = FMath::Clamp(Desired.Pitch, -35.f, 10.f);
		const FRotator Current = Controller->GetControlRotation();
		Controller->SetControlRotation(FMath::RInterpTo(Current, Desired, DeltaSeconds, 10.f));
	}
}

// --- Interacción -------------------------------------------------------------

AActor* ADreamPlayerCharacter::FindBestInteractable() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DreamInteract), false, this);
	FCollisionObjectQueryParams ObjectParams(FCollisionObjectQueryParams::AllObjects);
	World->OverlapMultiByObjectType(Overlaps, GetActorLocation(), FQuat::Identity, ObjectParams, FCollisionShape::MakeSphere(InteractionRadius), Params);

	AActor* Best = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Actor = Overlap.GetActor();
		if (!Actor || !Actor->Implements<UDreamInteractable>())
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(Actor->GetActorLocation(), GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Actor;
		}
	}
	return Best;
}

void ADreamPlayerCharacter::TryInteract()
{
	if (IsDead() || IsBusy() || bFallingIntoHole || bIsClimbing)
	{
		return;
	}
	if (AActor* Target = FindBestInteractable())
	{
		IDreamInteractable::Execute_Interact(Target, this);
	}
}

// --- Muerte y reaparición ------------------------------------------------------

void ADreamPlayerCharacter::HandleDeath(AActor* Killer, EDreamDeathCause Cause)
{
	Super::HandleDeath(Killer, Cause);

	SetLockOnTarget(nullptr);
	StopBlocking();
	bIsAtNightLight = false;
	SpecialCharge = 0;

	// Si había una mancha sin recoger, se pierde para siempre.
	if (ADreamRealityPickup* OldPickup = DroppedReality.Get())
	{
		OldPickup->Destroy();
	}
	DroppedReality.Reset();

	if (FragmentedReality > 0 && RealityPickupClass)
	{
		// Caer a un agujero deja la mancha en el último suelo seguro, no en el vacío.
		const FVector DropLocation = (Cause == EDreamDeathCause::Damage) ? GetActorLocation() : LastSafeLocation;

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ADreamRealityPickup* Pickup = GetWorld()->SpawnActor<ADreamRealityPickup>(RealityPickupClass, DropLocation, FRotator::ZeroRotator, SpawnParams))
		{
			Pickup->Amount = FragmentedReality;
			DroppedReality = Pickup;
		}
		FragmentedReality = 0;
		OnRealityChanged.Broadcast(FragmentedReality);
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		DisableInput(PC);
	}

	GetWorldTimerManager().SetTimer(RespawnTimer, this, &ADreamPlayerCharacter::Respawn, RespawnDelay, false);

	// Se guarda ya: salir del juego al morir no salva la realidad perdida.
	UDreamSaveSubsystem::RequestAutosave(this);
}

void ADreamPlayerCharacter::Respawn()
{
	ResetFallState();
	Attributes->bInvulnerable = false;

	SetActorLocationAndRotation(RespawnTransform.GetLocation(), RespawnTransform.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	if (Controller)
	{
		Controller->SetControlRotation(RespawnTransform.Rotator());
	}

	Attributes->RestoreAll();
	EyeDropCharges = bHasEyeDrops ? MaxEyeDropCharges : 0;
	bIsDrinking = false;
	LastSafeLocation = GetActorLocation();
	SafeLocationCandidate = LastSafeLocation;

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		EnableInput(PC);
	}

	if (ADreamingGameMode* GM = GetWorld()->GetAuthGameMode<ADreamingGameMode>())
	{
		GM->ResetWorld();
	}

	OnRespawned();
}
