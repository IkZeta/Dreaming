#include "Core/DreamAssets.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/PrimitiveComponent.h"

#include "Animation/AnimSequence.h"
#include "Animation/DreamAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"
#include "AnimationRuntime.h"

namespace
{
	template <typename T>
	T* LoadIfExists(const TCHAR* Path)
	{
		// Comprobar antes que el paquete existe evita errores en el registro cuando aún no se han importado.
		const FString PackageName = FPackageName::ObjectPathToPackageName(FString(Path));
		if (!FindObject<T>(nullptr, Path) && !FPackageName::DoesPackageExist(PackageName))
		{
			return nullptr;
		}
		return LoadObject<T>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
}

USkeletalMesh* DreamAssets::LoadSkeletal(const TCHAR* Path)
{
	return LoadIfExists<USkeletalMesh>(Path);
}

UStaticMesh* DreamAssets::LoadStatic(const TCHAR* Path)
{
	// Si el modelo tiene versión de Tripo (/Game/Dreaming/Tripo/<Carpeta>/SM_X, de tools/tripo/assets_tripo.py),
	// se usa esa: mismo nombre, pivote y tamaño que el de Blender al que sustituye.
	static const FString Root = TEXT("/Game/Dreaming/");
	const FString Original(Path);
	if (Original.StartsWith(Root) && !Original.StartsWith(Root + TEXT("Tripo/")))
	{
		const FString TripoPath = Root + TEXT("Tripo/") + Original.RightChop(Root.Len());
		if (UStaticMesh* Tripo = LoadIfExists<UStaticMesh>(*TripoPath))
		{
			return Tripo;
		}
	}
	return LoadIfExists<UStaticMesh>(Path);
}

UAnimSequence* DreamAssets::LoadAnim(const FString& Character, const TCHAR* Action)
{
	if (Character.IsEmpty() || !Action || !*Action)
	{
		return nullptr;
	}
	const FString Name = FString::Printf(TEXT("A_%s_%s"), *Character, Action);
	const FString Path = FString::Printf(TEXT("/Game/Dreaming/Anims/%s/%s.%s"), *Character, *Name, *Name);
	return LoadIfExists<UAnimSequence>(*Path);
}

bool DreamAssets::CatBringsOwnCloud()
{
	return LoadStatic(SinisterCatCloudTripo) != nullptr
		&& (LoadSkeletal(SinisterCatTripoRigged) != nullptr || LoadStatic(SinisterCatTripo) != nullptr);
}

namespace
{
	USkeletalMeshComponent* MakeAnimatedCat(USceneComponent* Parent, USkeletalMesh* CatMesh, float GroundZ)
	{
		USkeletalMeshComponent* Cat = NewObject<USkeletalMeshComponent>(Parent->GetOwner(), TEXT("CatModel"));
		Cat->SetSkeletalMesh(CatMesh);
		Cat->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Cat->SetupAttachment(Parent);
		Cat->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
		// Apoya el punto más bajo del modelo en el suelo del sitio donde lo ponemos (aunque el pivote no esté en las patas).
		Cat->SetRelativeLocation(FVector(0.f, 0.f, -GroundZ));
		// Animación nativa (reposo y hablar) si están importadas A_SinisterCat_*.
		// Las lleva UDreamAnimInstance; no usar PlayAnimation, que la sustituiría por un nodo simple y el gato
		// no podría hablar ni salir de la nube.
		Cat->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		Cat->SetAnimInstanceClass(UDreamAnimInstance::StaticClass());
		Cat->RegisterComponent();
		return Cat;
	}

	void AddTripoCatCloud(USceneComponent* CatRoot)
	{
		// La nube de Tripo comparte pivote con el gato: va pegada a él sin desplazamiento.
		// Su material (M_SinisterCat_Cloud) es translúcido y se ondula solo (importar_tripo.py).
		if (UStaticMesh* CloudTripo = DreamAssets::LoadStatic(DreamAssets::SinisterCatCloudTripo))
		{
			UStaticMeshComponent* Cloud = NewObject<UStaticMeshComponent>(CatRoot->GetOwner(), TEXT("CatCloudModel"));
			Cloud->SetStaticMesh(CloudTripo);
			Cloud->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Cloud->SetCastShadow(false);
			Cloud->SetupAttachment(CatRoot);
			Cloud->RegisterComponent();
		}
	}
}

USceneComponent* DreamAssets::SpawnCatModel(USceneComponent* Parent, USkeletalMeshComponent** OutSkeletal)
{
	if (OutSkeletal)
	{
		*OutSkeletal = nullptr;
	}
	if (!Parent)
	{
		return nullptr;
	}

	// 1) Gato de Tripo riggeado, con sus animaciones, sobre su nube.
	if (USkeletalMesh* CatRigged = LoadSkeletal(SinisterCatTripoRigged))
	{
		USkeletalMeshComponent* Cat = MakeAnimatedCat(Parent, CatRigged, 0.f);
		AddTripoCatCloud(Cat);
		if (OutSkeletal)
		{
			*OutSkeletal = Cat;
		}
		return Cat;
	}

	// 2) Gato de Tripo estático (si aún no se ha importado el riggeado).
	if (UStaticMesh* CatTripo = LoadStatic(SinisterCatTripo))
	{
		UStaticMeshComponent* Cat = NewObject<UStaticMeshComponent>(Parent->GetOwner(), TEXT("CatModel"));
		Cat->SetStaticMesh(CatTripo);
		Cat->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Cat->SetupAttachment(Parent);
		Cat->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
		Cat->RegisterComponent();
		AddTripoCatCloud(Cat);
		return Cat;
	}

	// 3) Gato de Blender.
	USkeletalMesh* CatMesh = LoadSkeletal(SinisterCat);
	if (!CatMesh)
	{
		return nullptr;
	}
	USkeletalMeshComponent* Cat = MakeAnimatedCat(Parent, CatMesh, CatMesh->GetImportedBounds().GetBox().Min.Z);
	if (OutSkeletal)
	{
		*OutSkeletal = Cat;
	}
	return Cat;
}

UMaterialInstanceDynamic* DreamAssets::CreatePlaceholderMID(UPrimitiveComponent* Component)
{
	if (!Component)
	{
		return nullptr;
	}
	UMaterialInterface* Base = LoadIfExists<UMaterialInterface>(PlaceholderMaterial);
	if (!Base)
	{
		Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}
	if (Base)
	{
		Component->SetMaterial(0, Base);
	}
	return Component->CreateAndSetMaterialInstanceDynamic(0);
}

bool DreamAssets::FistWeaponTransform(const USkeletalMesh* Mesh, FName HandBone, FTransform& OutRelative)
{
	if (!Mesh)
	{
		return false;
	}
	const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
	FString Side = HandBone.ToString();
	if (!Side.StartsWith(TEXT("hand_")))
	{
		return false;
	}
	Side.RightChopInline(5); // "r" o "l"
	const int32 Hand = Ref.FindBoneIndex(HandBone);
	const int32 Index = Ref.FindBoneIndex(*FString::Printf(TEXT("index_01_%s"), *Side));
	const int32 Pinky = Ref.FindBoneIndex(*FString::Printf(TEXT("pinky_01_%s"), *Side));
	const int32 Middle = Ref.FindBoneIndex(*FString::Printf(TEXT("middle_01_%s"), *Side));
	if (Hand == INDEX_NONE || Index == INDEX_NONE || Pinky == INDEX_NONE || Middle == INDEX_NONE)
	{
		return false;
	}
	const FTransform HandCS = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Hand);
	const FVector H = HandCS.GetLocation();
	const FVector I = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Index).GetLocation();
	const FVector P = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Pinky).GetLocation();
	const FVector M = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Middle).GetLocation();

	// k: de meñique a índice (sale por el pulgar); d: de la muñeca a los nudillos, perpendicular a k.
	const FVector K = (I - P).GetSafeNormal();
	const FVector D = ((M - H) - K * FVector::DotProduct(M - H, K)).GetSafeNormal();
	if (K.IsNearlyZero() || D.IsNearlyZero())
	{
		return false;
	}
	// El arma se inclina un poco hacia la muñeca (arriba con el brazo caído) y deja 5 cm de mango bajo el puño.
	constexpr float TiltDeg = 20.f;
	constexpr float GripCm = 5.f;
	const float Tilt = FMath::DegreesToRadians(TiltDeg);
	const FVector A = (K * FMath::Cos(Tilt) - D * FMath::Sin(Tilt)).GetSafeNormal();
	const FVector Center = H + (M - H) * 0.8f;
	const FTransform WeaponCS(FRotationMatrix::MakeFromZX(A, D).ToQuat(), Center - A * GripCm);
	OutRelative = WeaponCS.GetRelativeTransform(HandCS);
	OutRelative.SetScale3D(FVector::OneVector);
	return true;
}
