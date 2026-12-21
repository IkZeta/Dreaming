#pragma once

#include "CoreMinimal.h"

class USkeletalMesh;
class UAnimSequence;
class UStaticMesh;
class USceneComponent;
class USkeletalMeshComponent;

/**
 * Rutas de los modelos importados desde Blender (tools/unreal/importar_dreaming.py)
 * y ayudas para cargarlos sin romper nada si todavía no están en el proyecto:
 * si un asset no existe se devuelve nullptr y el juego sigue con las formas provisionales.
 *
 * Convenciones de los modelos: pivote en los pies, miran a +Y (Yaw -90 para mirar a +X),
 * sin socket de arma (se usa el hueso "hand_r"); las armas tienen el pivote en la empuñadura y apuntan a +Z.
 */
class UMaterialInstanceDynamic;
class UPrimitiveComponent;

namespace DreamAssets
{
	// Personajes
	// Kroker de Tripo (tools/unreal/importar_tripo.py); si no está, el de Blender (KrokerBlender).
	inline const TCHAR* Kroker = TEXT("/Game/Dreaming/Tripo/Characters/SK_Kroker.SK_Kroker");
	inline const TCHAR* KrokerBlender = TEXT("/Game/Dreaming/Characters/SK_Kroker.SK_Kroker");
	inline const TCHAR* SinisterCat = TEXT("/Game/Dreaming/Characters/SK_SinisterCat.SK_SinisterCat");
	// Gato de Tripo: riggeado en Blender (anims_dreaming.py --rig) y su nube aparte, con el mismo pivote
	// (centro de la base de la nube). SM_SinisterCat es la versión estática, por si falta la riggeada.
	inline const TCHAR* SinisterCatTripoRigged = TEXT("/Game/Dreaming/Tripo/Characters/SK_SinisterCat.SK_SinisterCat");
	inline const TCHAR* SinisterCatTripo = TEXT("/Game/Dreaming/Tripo/Characters/SM_SinisterCat.SM_SinisterCat");
	inline const TCHAR* SinisterCatCloudTripo = TEXT("/Game/Dreaming/Tripo/Characters/SM_SinisterCat_Cloud.SM_SinisterCat_Cloud");
	// Foox de Tripo: riggeado en Blender (anims_dreaming.py --only Foox --rig SM_Foox.fbx); si no está, el de Blender.
	inline const TCHAR* Foox = TEXT("/Game/Dreaming/Tripo/Characters/SK_Foox.SK_Foox");
	inline const TCHAR* FooxBlender = TEXT("/Game/Dreaming/Enemies/SK_Foox.SK_Foox");
	inline const TCHAR* Maton = TEXT("/Game/Dreaming/Enemies/SK_Maton.SK_Maton");
	inline const TCHAR* Armatoste = TEXT("/Game/Dreaming/Enemies/SK_Armatoste.SK_Armatoste");
	inline const TCHAR* BedBoss = TEXT("/Game/Dreaming/Bosses/SK_BedBoss.SK_BedBoss");

	// Armas
	inline const TCHAR* Bat = TEXT("/Game/Dreaming/Weapons/SM_Bat.SM_Bat");
	inline const TCHAR* Pillow = TEXT("/Game/Dreaming/Weapons/SM_Pillow.SM_Pillow");
	inline const TCHAR* StoryBook = TEXT("/Game/Dreaming/Weapons/SM_StoryBook.SM_StoryBook");
	inline const TCHAR* FingerGun = TEXT("/Game/Dreaming/Weapons/SM_FingerGun.SM_FingerGun");

	// Mundo
	inline const TCHAR* NightLightWall = TEXT("/Game/Dreaming/World/SM_NightLight_Wall.SM_NightLight_Wall");
	inline const TCHAR* NightLightFloor = TEXT("/Game/Dreaming/World/SM_NightLight_Floor.SM_NightLight_Floor");
	inline const TCHAR* DreamHole = TEXT("/Game/Dreaming/World/SM_DreamHole.SM_DreamHole");
	inline const TCHAR* DreamHoleLid = TEXT("/Game/Dreaming/World/SM_DreamHole_Lid.SM_DreamHole_Lid");
	inline const TCHAR* RealityShard = TEXT("/Game/Dreaming/World/SM_RealityShard.SM_RealityShard");
	inline const TCHAR* Ladder = TEXT("/Game/Dreaming/World/SM_Ladder.SM_Ladder");
	inline const TCHAR* BedroomDoor = TEXT("/Game/Dreaming/House/SM_Door_Bedroom.SM_Door_Bedroom");
	inline const TCHAR* DreamCloud = TEXT("/Game/Dreaming/World/SM_DreamCloud.SM_DreamCloud");
	inline const TCHAR* RealityStain = TEXT("/Game/Dreaming/World/SM_RealityStain.SM_RealityStain");

	/** Carga un esqueleto/malla sin avisos si no existe. */
	DREAMING_API USkeletalMesh* LoadSkeletal(const TCHAR* Path);
	DREAMING_API UStaticMesh* LoadStatic(const TCHAR* Path);

	/** Material de color liso para las piezas provisionales (parámetro vectorial "Color"). */
	inline const TCHAR* PlaceholderMaterial = TEXT("/Game/Dreaming/Materials/M_PlaceholderColor.M_PlaceholderColor");

	/**
	 * Material dinámico de color para una pieza provisional: usa M_PlaceholderColor si existe y si no
	 * BasicShapeMaterial, siempre con el parámetro "Color".
	 */
	DREAMING_API UMaterialInstanceDynamic* CreatePlaceholderMID(UPrimitiveComponent* Component);

	/**
	 * Animaciones (tools/blender/anims_dreaming.py + tools/unreal/importar_animaciones.py):
	 * /Game/Dreaming/Anims/<Personaje>/A_<Personaje>_<Accion>. nullptr si no está importada.
	 */
	DREAMING_API UAnimSequence* LoadAnim(const FString& Character, const TCHAR* Action);

	/**
	 * Crea en tiempo de ejecución el modelo del gato misterioso bajo Parent (mirando hacia el +X de Parent).
	 * Usa el gato de Tripo (animado si está SK_SinisterCat de Tripo, si no estático) con su nube translúcida;
	 * si no está, el SK_SinisterCat de Blender. Los esqueléticos llevan UDreamAnimInstance (A_SinisterCat_*). Devuelve el componente raíz del modelo, o nullptr si no hay ninguno.
	 * Si OutSkeletal no es nulo, recibe la malla esquelética del gato (para sus animaciones), o nullptr si es estático.
	 */
	DREAMING_API USceneComponent* SpawnCatModel(USceneComponent* Parent, USkeletalMeshComponent** OutSkeletal = nullptr);

	/** true si el gato que saldrá es el de Tripo, que trae su propia nube. */
	DREAMING_API bool CatBringsOwnCloud();

	/**
	 * Para esqueletos con dedos (el Kroker de Tripo): dónde va un arma (pivote en la empuñadura, hacia +Z)
	 * para que cruce el puño de HandBone saliendo por el lado del pulgar, como se coge un bate, en vez de
	 * seguir la dirección del hueso. Se calcula en la pose de referencia con los nudillos (index_01, pinky_01
	 * y middle_01 del mismo lado). Devuelve false si faltan esos huesos.
	 * @param OutRelative  transformación relativa al hueso, para el componente del arma.
	 */
	DREAMING_API bool FistWeaponTransform(const USkeletalMesh* Mesh, FName HandBone, FTransform& OutRelative);
}
