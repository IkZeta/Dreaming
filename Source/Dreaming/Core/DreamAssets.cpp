#include "Core/DreamAssets.h"

#include "Components/SkeletalMeshComponent.h"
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

USkeletalMeshComponent* DreamAssets::SpawnCatModel(USceneComponent* Parent)
{
	USkeletalMesh* CatMesh = Parent ? LoadSkeletal(SinisterCat) : nullptr;
	if (!CatMesh)
	{
		return nullptr;
	}
	USkeletalMeshComponent* Cat = NewObject<USkeletalMeshComponent>(Parent->GetOwner(), TEXT("CatModel"));
	Cat->SetSkeletalMesh(CatMesh);
	Cat->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Cat->SetupAttachment(Parent);
	Cat->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	Cat->RegisterComponent();
	return Cat;
}
