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
	return LoadStatic(SinisterCatTripo) != nullptr;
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

	// Gato de Tripo: el gato y su nube son mallas aparte con el mismo pivote, para que la nube lleve
	// su propio material translúcido (M_SinisterCat_Cloud, lo deja así importar_tripo.py).
	if (UStaticMesh* CatTripo = LoadStatic(SinisterCatTripo))
	{
		UStaticMeshComponent* Cat = NewObject<UStaticMeshComponent>(Parent->GetOwner(), TEXT("CatModel"));
		Cat->SetStaticMesh(CatTripo);
		Cat->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Cat->SetupAttachment(Parent);
		Cat->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
		const float LowestZ = CatTripo->GetBoundingBox().Min.Z;
		Cat->SetRelativeLocation(FVector(0.f, 0.f, -LowestZ));
		Cat->RegisterComponent();
		if (UStaticMesh* CloudTripo = LoadStatic(SinisterCatCloudTripo))
		{
			UStaticMeshComponent* Cloud = NewObject<UStaticMeshComponent>(Parent->GetOwner(), TEXT("CatCloudModel"));
			Cloud->SetStaticMesh(CloudTripo);
			Cloud->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Cloud->SetCastShadow(false);
			Cloud->SetupAttachment(Cat);
			Cloud->RegisterComponent();
		}
		return Cat;
	}

	USkeletalMesh* CatMesh = LoadSkeletal(SinisterCat);
	if (!CatMesh)
	{
		return nullptr;
	}
	USkeletalMeshComponent* Cat = NewObject<USkeletalMeshComponent>(Parent->GetOwner(), TEXT("CatModel"));
	Cat->SetSkeletalMesh(CatMesh);
	Cat->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Cat->SetupAttachment(Parent);
	Cat->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	// Apoya el punto más bajo del modelo en el suelo del sitio donde lo ponemos (aunque el pivote no esté en las patas).
	const float LowestZ = CatMesh->GetImportedBounds().GetBox().Min.Z;
	Cat->SetRelativeLocation(FVector(0.f, 0.f, -LowestZ));
	// Animación nativa (reposo y hablar) si están importadas A_SinisterCat_*.
	Cat->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	Cat->SetAnimInstanceClass(UDreamAnimInstance::StaticClass());
	Cat->RegisterComponent();
	// Las animaciones (Idle, Talk, Appear, Vanish) las lleva UDreamAnimInstance; no usar PlayAnimation,
	// que la sustituiría por un nodo simple y el gato no podría hablar ni salir de la nube.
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
