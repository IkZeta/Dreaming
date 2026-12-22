#include "Animation/DreamAnimInstance.h"

#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "Components/SkeletalMeshComponent.h"
#include "Characters/DreamCharacterBase.h"
#include "Combat/DreamWeaponData.h"
#include "Core/DreamAssets.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Pawn.h"

namespace
{
	const TCHAR* AnimName(EDreamAnim Action)
	{
		switch (Action)
		{
		case EDreamAnim::Idle: return TEXT("Idle");
		case EDreamAnim::Walk: return TEXT("Walk");
		case EDreamAnim::Run: return TEXT("Run");
		case EDreamAnim::AttackLight: return TEXT("AttackLight");
		case EDreamAnim::AttackHeavy: return TEXT("AttackHeavy");
		case EDreamAnim::CastLight: return TEXT("CastLight");
		case EDreamAnim::CastHeavy: return TEXT("CastHeavy");
		case EDreamAnim::Roll: return TEXT("Roll");
		case EDreamAnim::Backstep: return TEXT("Backstep");
		case EDreamAnim::Hit: return TEXT("Hit");
		case EDreamAnim::Death: return TEXT("Death");
		case EDreamAnim::Drink: return TEXT("Drink");
		case EDreamAnim::SitDown: return TEXT("SitDown");
		case EDreamAnim::SitIdle: return TEXT("SitIdle");
		case EDreamAnim::StandUp: return TEXT("StandUp");
		case EDreamAnim::FallHole: return TEXT("FallHole");
		case EDreamAnim::Talk: return TEXT("Talk");
		case EDreamAnim::SpecialSweep: return TEXT("SpecialSweep");
		case EDreamAnim::SpecialSlam: return TEXT("SpecialSlam");
		case EDreamAnim::SpecialCast: return TEXT("SpecialCast");
		case EDreamAnim::BlockIdle: return TEXT("BlockIdle");
		case EDreamAnim::Parry: return TEXT("Parry");
		case EDreamAnim::ClimbLadder: return TEXT("ClimbLadder");
		case EDreamAnim::Appear: return TEXT("Appear");
		case EDreamAnim::Vanish: return TEXT("Vanish");
		case EDreamAnim::Grab: return TEXT("Grab");
		case EDreamAnim::HandGrip: return TEXT("HandGrip");
		default: return TEXT("");
		}
	}

	/** Suaviza la entrada/salida de los fundidos. */
	float Ease(float Alpha)
	{
		Alpha = FMath::Clamp(Alpha, 0.f, 1.f);
		return Alpha * Alpha * (3.f - 2.f * Alpha);
	}
}

// --- Proxy (evaluación de la pose) ------------------------------------------------------

void FDreamAnimInstanceProxy::BuildUpperBodyMask(const FCompactPose& Pose)
{
	// Parte de arriba = spine_01 y todo lo que cuelga de él. Si no existe (bichos sin columna), no hay máscara.
	const FBoneContainer& Bones = Pose.GetBoneContainer();
	const FReferenceSkeleton& RefSkeleton = Bones.GetReferenceSkeleton();
	const int32 SpineIndex = RefSkeleton.FindBoneIndex(TEXT("spine_01"));
	bHasUpperBody = SpineIndex != INDEX_NONE;
	UpperBodyMask.Reset();
	UpperBodyMask.SetNumZeroed(Pose.GetNumBones());
	RightFingerMask.Reset();
	RightFingerMask.SetNumZeroed(Pose.GetNumBones());
	for (FCompactPoseBoneIndex BoneIndex : Pose.ForEachBoneIndex())
	{
		const FString Name = RefSkeleton.GetBoneName(Bones.MakeMeshPoseIndex(BoneIndex).GetInt()).ToString();
		RightFingerMask[BoneIndex.GetInt()] = Name.EndsWith(TEXT("_r")) &&
			(Name.StartsWith(TEXT("index_")) || Name.StartsWith(TEXT("middle_")) || Name.StartsWith(TEXT("ring_")) ||
			 Name.StartsWith(TEXT("pinky_")) || Name.StartsWith(TEXT("thumb_")));
	}
	if (!bHasUpperBody)
	{
		return;
	}
	for (FCompactPoseBoneIndex BoneIndex : Pose.ForEachBoneIndex())
	{
		int32 MeshIndex = Bones.MakeMeshPoseIndex(BoneIndex).GetInt();
		bool bUpper = false;
		while (MeshIndex != INDEX_NONE)
		{
			if (MeshIndex == SpineIndex)
			{
				bUpper = true;
				break;
			}
			MeshIndex = RefSkeleton.GetParentIndex(MeshIndex);
		}
		UpperBodyMask[BoneIndex.GetInt()] = bUpper;
	}
}

void FDreamAnimInstanceProxy::BlendSlot(const FDreamAnimSlot& Slot, float MoveAlpha, FPoseContext& InOut)
{
	if (!Slot.Anim || Slot.Weight <= KINDA_SMALL_NUMBER)
	{
		return;
	}
	FPoseContext ActionPose(this);
	FAnimationPoseData PoseData(ActionPose);
	Slot.Anim->GetAnimationPose(PoseData, FAnimExtractContext(static_cast<double>(Slot.Time), false, FDeltaTimeRecord(), Slot.bLoop));

	const float Weight = Ease(Slot.Weight);
	// Las piernas siguen andando si la acción es de "medio cuerpo" y el personaje se mueve.
	const float LowerWeight = (Slot.bUpperBody && bHasUpperBody) ? Weight * (1.f - MoveAlpha) : Weight;
	for (FCompactPoseBoneIndex BoneIndex : InOut.Pose.ForEachBoneIndex())
	{
		const int32 Index = BoneIndex.GetInt();
		const bool bUpper = UpperBodyMask.IsValidIndex(Index) && UpperBodyMask[Index];
		const float W = (bUpper || !bHasUpperBody) ? Weight : LowerWeight;
		if (W >= 1.f - KINDA_SMALL_NUMBER)
		{
			InOut.Pose[BoneIndex] = ActionPose.Pose[BoneIndex];
		}
		else if (W > KINDA_SMALL_NUMBER)
		{
			InOut.Pose[BoneIndex].BlendWith(ActionPose.Pose[BoneIndex], W);
		}
	}
}

bool FDreamAnimInstanceProxy::Evaluate(FPoseContext& Output)
{
	const FDreamAnimSnapshot& S = Snapshot;
	if (!S.Idle && !S.Walk && !S.Current.Anim && !S.Previous.Anim)
	{
		Output.ResetToRefPose();
		return true;
	}

	BuildUpperBodyMask(Output.Pose);

	// 1) Locomoción: reposo -> andar -> correr según la velocidad.
	if (S.Idle)
	{
		FAnimationPoseData PoseData(Output);
		S.Idle->GetAnimationPose(PoseData, FAnimExtractContext(static_cast<double>(S.IdleTime), false, FDeltaTimeRecord(), true));
	}
	else
	{
		Output.ResetToRefPose();
	}

	auto BlendLoco = [&](UAnimSequence* Anim, float Weight)
	{
		if (!Anim || Weight <= KINDA_SMALL_NUMBER)
		{
			return;
		}
		FPoseContext Loco(this);
		FAnimationPoseData PoseData(Loco);
		const float Time = S.LocoPhase * Anim->GetPlayLength();
		Anim->GetAnimationPose(PoseData, FAnimExtractContext(static_cast<double>(Time), false, FDeltaTimeRecord(), true));
		for (FCompactPoseBoneIndex BoneIndex : Output.Pose.ForEachBoneIndex())
		{
			Output.Pose[BoneIndex].BlendWith(Loco.Pose[BoneIndex], Weight);
		}
	};
	BlendLoco(S.Walk, S.WalkWeight);
	BlendLoco(S.Run, S.RunWeight);

	// 2) Acciones por encima: la que se va apagando y la actual.
	BlendSlot(S.Previous, S.MoveAlpha, Output);
	BlendSlot(S.Current, S.MoveAlpha, Output);

	// 3) Puño derecho cerrado si lleva arma (solo los dedos).
	ApplyHandGrip(Output);

	Output.Pose.NormalizeRotations();
	return true;
}

void FDreamAnimInstanceProxy::ApplyHandGrip(FPoseContext& InOut)
{
	const float Weight = Ease(Snapshot.HandGripWeight);
	if (!Snapshot.HandGrip || Weight <= KINDA_SMALL_NUMBER)
	{
		return;
	}
	FPoseContext GripPose(this);
	FAnimationPoseData PoseData(GripPose);
	Snapshot.HandGrip->GetAnimationPose(PoseData, FAnimExtractContext(0.0, false, FDeltaTimeRecord(), false));
	for (FCompactPoseBoneIndex BoneIndex : InOut.Pose.ForEachBoneIndex())
	{
		const int32 Index = BoneIndex.GetInt();
		if (RightFingerMask.IsValidIndex(Index) && RightFingerMask[Index])
		{
			InOut.Pose[BoneIndex].BlendWith(GripPose.Pose[BoneIndex], Weight);
		}
	}
}

// --- AnimInstance (estado en el hilo del juego) -----------------------------------------

FAnimInstanceProxy* UDreamAnimInstance::CreateAnimInstanceProxy()
{
	return new FDreamAnimInstanceProxy(this);
}

void UDreamAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete InProxy;
}

void UDreamAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	ReloadAnimations();
}

void UDreamAnimInstance::ReloadAnimations()
{
	Anims.Reset();
	Anims.SetNum(static_cast<int32>(EDreamAnim::MAX));

	const USkeletalMeshComponent* MeshComp = GetSkelMeshComponent();
	const USkeletalMesh* Mesh = MeshComp ? MeshComp->GetSkeletalMeshAsset() : nullptr;
	if (!Mesh)
	{
		return;
	}
	FString Prefix = AnimPrefix;
	if (Prefix.IsEmpty())
	{
		Prefix = Mesh->GetName();
		Prefix.RemoveFromStart(TEXT("SK_"));
	}
	for (int32 i = 0; i < static_cast<int32>(EDreamAnim::MAX); ++i)
	{
		UAnimSequence* Seq = DreamAssets::LoadAnim(Prefix, AnimName(static_cast<EDreamAnim>(i)));
		// Solo se aceptan animaciones del mismo esqueleto que la malla.
		if (Seq && Seq->GetSkeleton() == Mesh->GetSkeleton())
		{
			Anims[i] = Seq;
		}
	}
}

UAnimSequence* UDreamAnimInstance::GetAnim(EDreamAnim Action) const
{
	const int32 Index = static_cast<int32>(Action);
	return Anims.IsValidIndex(Index) ? Anims[Index].Get() : nullptr;
}

bool UDreamAnimInstance::HasAnim(EDreamAnim Action) const
{
	return GetAnim(Action) != nullptr;
}

bool UDreamAnimInstance::IsPlayingAction(EDreamAnim Action) const
{
	return Current.IsActive() && !Current.bStopping && Current.Anim == GetAnim(Action) && Current.Anim != nullptr;
}

bool UDreamAnimInstance::PlayAction(EDreamAnim Action, float Duration, bool bLoop, bool bHold, bool bUpperBody,
	float BlendIn, float BlendOut, EDreamAnim NextLoop)
{
	UAnimSequence* Anim = GetAnim(Action);
	if (!Anim)
	{
		return false;
	}
	const float Length = FMath::Max(Anim->GetPlayLength(), 0.01f);

	// La acción que sonaba se apaga mientras entra la nueva.
	if (Current.IsActive())
	{
		Previous = Current;
		Previous.bStopping = true;
		Previous.BlendOut = FMath::Max(BlendIn, 0.01f);
	}

	Current = FDreamAnimSlot();
	Current.Anim = Anim;
	Current.NextLoop = GetAnim(NextLoop);
	Current.Rate = Duration > 0.f ? Length / Duration : 1.f;
	Current.BlendIn = FMath::Max(BlendIn, 0.01f);
	Current.BlendOut = FMath::Max(BlendOut, 0.01f);
	Current.bLoop = bLoop;
	Current.bHold = bHold;
	Current.bUpperBody = bUpperBody;
	CurrentAction = Action;
	return true;
}

void UDreamAnimInstance::StopAction(float BlendOut)
{
	if (Current.IsActive())
	{
		Current.bStopping = true;
		Current.BlendOut = FMath::Max(BlendOut, 0.01f);
	}
}

void UDreamAnimInstance::ResetToLocomotion()
{
	Current = FDreamAnimSlot();
	Previous = FDreamAnimSlot();
	CurrentAction = EDreamAnim::MAX;
}

void UDreamAnimInstance::TickSlot(FDreamAnimSlot& Slot, float DeltaSeconds, bool bIsCurrent)
{
	if (!Slot.IsActive())
	{
		return;
	}
	const float Length = FMath::Max(Slot.Anim->GetPlayLength(), 0.01f);
	Slot.Time += DeltaSeconds * Slot.Rate;

	if (Slot.bLoop)
	{
		Slot.Time = FMath::Fmod(Slot.Time, Length);
	}
	else if (Slot.bHold)
	{
		Slot.Time = FMath::Min(Slot.Time, Length);
	}
	else if (!Slot.bStopping)
	{
		// Empieza a soltarse justo para acabar el fundido con la animación.
		const float TimeLeft = (Length - Slot.Time) / FMath::Max(Slot.Rate, 0.01f);
		if (bIsCurrent && Slot.NextLoop && TimeLeft <= 0.f)
		{
			UAnimSequence* Next = Slot.NextLoop;
			const bool bUpper = Slot.bUpperBody;
			Previous = Slot;
			Previous.bStopping = true;
			Previous.BlendOut = 0.2f;
			Slot = FDreamAnimSlot();
			Slot.Anim = Next;
			Slot.bLoop = true;
			Slot.bUpperBody = bUpper;
			Slot.Weight = 1.f; // la pose de entrada coincide con el final de la anterior
			return;
		}
		if (!Slot.NextLoop && TimeLeft <= Slot.BlendOut)
		{
			Slot.bStopping = true;
		}
		Slot.Time = FMath::Min(Slot.Time, Length);
	}
	else
	{
		Slot.Time = FMath::Min(Slot.Time, Length);
	}

	if (Slot.bStopping)
	{
		Slot.Weight -= DeltaSeconds / Slot.BlendOut;
		if (Slot.Weight <= 0.f)
		{
			Slot = FDreamAnimSlot();
		}
	}
	else
	{
		Slot.Weight = FMath::Min(Slot.Weight + DeltaSeconds / Slot.BlendIn, 1.f);
	}
}

void UDreamAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	const APawn* Pawn = TryGetPawnOwner();
	const float Speed = Pawn ? Pawn->GetVelocity().Size2D() : 0.f;
	SmoothedSpeed = FMath::FInterpTo(SmoothedSpeed, Speed, DeltaSeconds, 10.f);

	UAnimSequence* Idle = GetAnim(EDreamAnim::Idle);
	UAnimSequence* Walk = GetAnim(EDreamAnim::Walk);
	UAnimSequence* Run = GetAnim(EDreamAnim::Run);

	// Pesos de la locomoción: reposo hasta ~10 cm/s, andar en WalkAnimSpeed, correr en RunAnimSpeed.
	const float WalkRef = FMath::Max(WalkAnimSpeed, 1.f);
	const float RunRef = FMath::Max(RunAnimSpeed, WalkRef + 1.f);
	const float MoveAlpha = Walk ? FMath::Clamp((SmoothedSpeed - 10.f) / (WalkRef * 0.6f), 0.f, 1.f) : 0.f;
	const float RunAlpha = Run ? FMath::Clamp((SmoothedSpeed - WalkRef) / (RunRef - WalkRef), 0.f, 1.f) : 0.f;

	// Fase común: la velocidad de reproducción sigue a la velocidad real para que no patinen los pies.
	if (Walk || Run)
	{
		const float WalkCycle = Walk ? Walk->GetPlayLength() : Run->GetPlayLength();
		const float RunCycle = Run ? Run->GetPlayLength() : WalkCycle;
		const float WalkRate = FMath::Clamp(SmoothedSpeed / WalkRef, 0.5f, 2.f) / FMath::Max(WalkCycle, 0.01f);
		const float RunRate = FMath::Clamp(SmoothedSpeed / RunRef, 0.5f, 2.f) / FMath::Max(RunCycle, 0.01f);
		const float PhaseRate = FMath::Lerp(WalkRate, RunRate, RunAlpha);
		LocoPhase = FMath::Fmod(LocoPhase + DeltaSeconds * PhaseRate, 1.f);
	}
	IdleTime += DeltaSeconds;
	if (Idle)
	{
		IdleTime = FMath::Fmod(IdleTime, FMath::Max(Idle->GetPlayLength(), 0.01f));
	}

	TickSlot(Previous, DeltaSeconds, false);
	TickSlot(Current, DeltaSeconds, true);
	if (!Current.IsActive())
	{
		CurrentAction = EDreamAnim::MAX;
	}

	FDreamAnimInstanceProxy& Proxy = GetProxyOnGameThread<FDreamAnimInstanceProxy>();
	FDreamAnimSnapshot& S = Proxy.Snapshot;
	S.Idle = Idle;
	S.Walk = Walk;
	S.Run = Run;
	S.IdleTime = IdleTime;
	S.LocoPhase = LocoPhase;
	S.WalkWeight = Run ? MoveAlpha * (1.f - RunAlpha) / FMath::Max(1.f - MoveAlpha * RunAlpha, 0.01f) : MoveAlpha;
	S.RunWeight = MoveAlpha * RunAlpha;
	S.MoveAlpha = MoveAlpha;
	S.Previous = Previous;
	S.Current = Current;

	// Puño: cerrado mientras el personaje lleva un arma (o si se pide a mano con bHandGrip).
	const ADreamCharacterBase* Character = Cast<ADreamCharacterBase>(GetOwningActor());
	const UDreamWeaponData* Weapon = Character ? Character->GetEquippedWeapon() : nullptr;
	const bool bGrip = bHandGrip || (Weapon && Weapon->Mesh != nullptr);
	HandGripWeight = FMath::FInterpConstantTo(HandGripWeight, bGrip ? 1.f : 0.f, DeltaSeconds, 6.f);
	S.HandGrip = GetAnim(EDreamAnim::HandGrip);
	S.HandGripWeight = HandGripWeight;
}
