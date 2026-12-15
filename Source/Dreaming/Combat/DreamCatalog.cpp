#include "Combat/DreamCatalog.h"

#include "Combat/DreamPajamaData.h"
#include "Combat/DreamProjectile.h"
#include "Combat/DreamStickerData.h"
#include "Combat/DreamWeaponData.h"
#include "Engine/StaticMesh.h"

#define LOCTEXT_NAMESPACE "DreamCatalog"

namespace
{
	UDreamWeaponData* MakeWeapon(UObject* Outer, const TCHAR* Id, FText Name, FText Description, EDreamWeaponCategory Category,
		UStaticMesh* Mesh, const FVector& MeshScale)
	{
		UDreamWeaponData* W = NewObject<UDreamWeaponData>(Outer, Id);
		W->DisplayName = Name;
		W->Description = Description;
		W->WeaponCategory = Category;
		W->Mesh = Mesh;
		W->MeshScale = MeshScale;
		if (Category == EDreamWeaponCategory::Magic)
		{
			W->ProjectileClass = ADreamProjectile::StaticClass();
		}
		return W;
	}

	UDreamStickerData* MakeSticker(UObject* Outer, const TCHAR* Id, FText Name, FText Description, const FLinearColor& Tint,
		std::initializer_list<FDreamModifier> Modifiers)
	{
		UDreamStickerData* S = NewObject<UDreamStickerData>(Outer, Id);
		S->DisplayName = Name;
		S->Description = Description;
		S->Tint = Tint;
		S->Modifiers = Modifiers;
		return S;
	}

	UDreamPajamaData* MakePajama(UObject* Outer, const TCHAR* Id, FText Name, FText Description, float Reduction, float Poise,
		float KnockRes, float Weight, const FLinearColor& Tint, std::initializer_list<FDreamModifier> Modifiers)
	{
		UDreamPajamaData* P = NewObject<UDreamPajamaData>(Outer, Id);
		P->DisplayName = Name;
		P->Description = Description;
		P->DamageReduction = Reduction;
		P->PoiseBonus = Poise;
		P->KnockbackResistanceBonus = KnockRes;
		P->Weight = Weight;
		P->PlaceholderTint = Tint;
		P->Modifiers = Modifiers;
		return P;
	}

	using M = EDreamModifier;
}

void DreamCatalog::CreateExtraWeapons(UObject* Outer, const FDreamCatalogMeshes& Meshes, TArray<UDreamWeaponData*>& OutWeapons)
{
	// --- Energía -------------------------------------------------------------------

	// Peluche-maza: un osito de trapo relleno de canicas. Lentísimo y brutal. Build de Fuerza pura.
	UDreamWeaponData* Teddy = MakeWeapon(Outer, TEXT("Weapon_TeddyMace"), LOCTEXT("TeddyMace", "Teddy mace"),
		LOCTEXT("TeddyMaceDesc", "A rag teddy bear stuffed with marbles. Slow, heavy and impossible to stop."),
		EDreamWeaponCategory::Energy, Meshes.Sphere, FVector(0.45f));
	Teddy->Weight = 12.f;
	Teddy->BaseDamage = 150.f;
	Teddy->Scaling.Add(EDreamStat::Strength, EDreamScalingGrade::A);
	Teddy->Requirements.Add(EDreamStat::Strength, 18);
	Teddy->HeavyDamageMultiplier = 1.7f;
	Teddy->KnockbackForce = 1000.f;
	Teddy->PoiseDamage = 40.f;
	Teddy->StaminaCost = 30.f;
	Teddy->HitDelay = 0.5f;
	Teddy->Recovery = 1.1f;
	Teddy->MeleeRange = 150.f;
	Teddy->MeleeArcDegrees = 100.f;
	Teddy->BlockDamageReduction = 0.8f;
	Teddy->SpecialAttack = EDreamSpecialAttack::Slam;
	Teddy->SpecialName = LOCTEXT("TeddySpecial", "Bear hug quake");
	Teddy->SpecialChargeHits = 2;
	Teddy->SpecialRadius = 420.f;
	Teddy->SpecialArcDegrees = 360.f;
	Teddy->SpecialKnockback = 2000.f;
	Teddy->SpecialPoiseDamage = 70.f;
	Teddy->SpecialHitDelay = 0.55f;
	Teddy->SpecialRecovery = 1.2f;
	OutWeapons.Add(Teddy);

	// Regla de 30 cm: largo alcance, rapidísima y poco empuje. Build de Destreza.
	UDreamWeaponData* Ruler = MakeWeapon(Outer, TEXT("Weapon_Ruler"), LOCTEXT("Ruler", "School ruler"),
		LOCTEXT("RulerDesc", "Thirty centimetres of pure discipline. Long reach, quick snaps."),
		EDreamWeaponCategory::Energy, Meshes.Cube, FVector(0.04f, 0.1f, 0.75f));
	Ruler->Weight = 2.f;
	Ruler->BaseDamage = 70.f;
	Ruler->Scaling.Add(EDreamStat::Dexterity, EDreamScalingGrade::A);
	Ruler->Scaling.Add(EDreamStat::Strength, EDreamScalingGrade::E);
	Ruler->Requirements.Add(EDreamStat::Dexterity, 12);
	Ruler->KnockbackForce = 350.f;
	Ruler->PoiseDamage = 10.f;
	Ruler->StaminaCost = 12.f;
	Ruler->HitDelay = 0.15f;
	Ruler->Recovery = 0.4f;
	Ruler->MeleeRange = 175.f;
	Ruler->MeleeArcDegrees = 60.f;
	Ruler->BlockDamageReduction = 0.45f;
	Ruler->SpecialAttack = EDreamSpecialAttack::Sweep;
	Ruler->SpecialName = LOCTEXT("RulerSpecial", "Detention flurry");
	Ruler->SpecialChargeHits = 3;
	Ruler->SpecialRadius = 280.f;
	Ruler->SpecialArcDegrees = 120.f;
	Ruler->SpecialDamageMultiplier = 1.6f;
	Ruler->SpecialKnockback = 900.f;
	Ruler->SpecialPoiseDamage = 35.f;
	Ruler->SpecialHitDelay = 0.2f;
	Ruler->SpecialRecovery = 0.6f;
	OutWeapons.Add(Ruler);

	// Zapatilla de mamá: corta, pero cada zapatillazo manda a volar. Energía con empuje y Destreza.
	UDreamWeaponData* Slipper = MakeWeapon(Outer, TEXT("Weapon_Slipper"), LOCTEXT("Slipper", "Mum's slipper"),
		LOCTEXT("SlipperDesc", "Every child knows what it means. Short reach, but it sends anything flying."),
		EDreamWeaponCategory::Energy, Meshes.Cube, FVector(0.3f, 0.12f, 0.06f));
	Slipper->Weight = 2.5f;
	Slipper->BaseDamage = 85.f;
	Slipper->Scaling.Add(EDreamStat::Dexterity, EDreamScalingGrade::B);
	Slipper->Scaling.Add(EDreamStat::Strength, EDreamScalingGrade::D);
	Slipper->Requirements.Add(EDreamStat::Dexterity, 10);
	Slipper->KnockbackForce = 850.f;
	Slipper->PoiseDamage = 20.f;
	Slipper->StaminaCost = 15.f;
	Slipper->HitDelay = 0.2f;
	Slipper->Recovery = 0.5f;
	Slipper->MeleeRange = 110.f;
	Slipper->MeleeArcDegrees = 90.f;
	Slipper->BlockDamageReduction = 0.5f;
	Slipper->SpecialAttack = EDreamSpecialAttack::Sweep;
	Slipper->SpecialName = LOCTEXT("SlipperSpecial", "The legendary slipper");
	Slipper->SpecialChargeHits = 3;
	Slipper->SpecialRadius = 260.f;
	Slipper->SpecialArcDegrees = 90.f;
	Slipper->SpecialDamageMultiplier = 1.5f;
	Slipper->SpecialKnockback = 2300.f;
	Slipper->SpecialPoiseDamage = 75.f;
	OutWeapons.Add(Slipper);

	// Espada de cartón: equilibrada, escala igual con Fuerza y Destreza. Buena para builds mixtas.
	UDreamWeaponData* Sword = MakeWeapon(Outer, TEXT("Weapon_CardboardSword"), LOCTEXT("CardboardSword", "Cardboard sword"),
		LOCTEXT("CardboardSwordDesc", "Cut from the box of the new fridge. Balanced, honest and a bit floppy."),
		EDreamWeaponCategory::Energy, Meshes.Cube, FVector(0.05f, 0.14f, 0.9f));
	Sword->Weight = 4.f;
	Sword->BaseDamage = 95.f;
	Sword->Scaling.Add(EDreamStat::Strength, EDreamScalingGrade::C);
	Sword->Scaling.Add(EDreamStat::Dexterity, EDreamScalingGrade::C);
	Sword->Requirements.Add(EDreamStat::Strength, 10);
	Sword->Requirements.Add(EDreamStat::Dexterity, 10);
	Sword->KnockbackForce = 550.f;
	Sword->PoiseDamage = 18.f;
	Sword->StaminaCost = 18.f;
	Sword->HitDelay = 0.25f;
	Sword->Recovery = 0.6f;
	Sword->MeleeRange = 150.f;
	Sword->MeleeArcDegrees = 110.f;
	Sword->BlockDamageReduction = 0.65f;
	Sword->SpecialAttack = EDreamSpecialAttack::Sweep;
	Sword->SpecialName = LOCTEXT("SwordSpecial", "Cardboard cyclone");
	Sword->SpecialChargeHits = 3;
	Sword->SpecialRadius = 300.f;
	Sword->SpecialArcDegrees = 360.f;
	Sword->SpecialKnockback = 1300.f;
	Sword->SpecialPoiseDamage = 45.f;
	OutWeapons.Add(Sword);

	// --- Mágicas -------------------------------------------------------------------------

	// Varita de juguete: el mayor daño mágico, pero cara en lucidez y lenta. Build de Imaginación pura.
	UDreamWeaponData* Wand = MakeWeapon(Outer, TEXT("Weapon_ToyWand"), LOCTEXT("ToyWand", "Toy wand"),
		LOCTEXT("ToyWandDesc", "It lights up and plays a little tune. In dreams, it also works."),
		EDreamWeaponCategory::Magic, Meshes.Cylinder, FVector(0.04f, 0.04f, 0.45f));
	Wand->Weight = 1.5f;
	Wand->BaseDamage = 120.f;
	Wand->Scaling.Add(EDreamStat::Imagination, EDreamScalingGrade::S);
	Wand->Requirements.Add(EDreamStat::Imagination, 18);
	Wand->LucidityCost = 14.f;
	Wand->StaminaCost = 12.f;
	Wand->KnockbackForce = 600.f;
	Wand->PoiseDamage = 18.f;
	Wand->HitDelay = 0.45f;
	Wand->Recovery = 0.85f;
	Wand->ProjectileSpeed = 1800.f;
	Wand->ProjectileScale = 1.3f;
	Wand->BlockDamageReduction = 0.3f;
	Wand->SpecialAttack = EDreamSpecialAttack::Volley;
	Wand->SpecialName = LOCTEXT("WandSpecial", "Shooting stars");
	Wand->SpecialChargeHits = 3;
	Wand->SpecialProjectiles = 3;
	Wand->SpecialArcDegrees = 25.f;
	Wand->SpecialDamageMultiplier = 1.2f;
	Wand->SpecialKnockback = 900.f;
	Wand->SpecialPoiseDamage = 40.f;
	OutWeapons.Add(Wand);

	// Pompero: burbujas lentas que casi no hacen daño pero empujan muchísimo. La "almohada" mágica.
	UDreamWeaponData* Bubbles = MakeWeapon(Outer, TEXT("Weapon_BubbleWand"), LOCTEXT("BubbleWand", "Bubble wand"),
		LOCTEXT("BubbleWandDesc", "Slow, wobbly bubbles that barely hurt, but shove anything into the nearest hole."),
		EDreamWeaponCategory::Magic, Meshes.Cylinder, FVector(0.05f, 0.05f, 0.35f));
	Bubbles->Weight = 2.f;
	Bubbles->BaseDamage = 40.f;
	Bubbles->Scaling.Add(EDreamStat::Imagination, EDreamScalingGrade::C);
	Bubbles->Scaling.Add(EDreamStat::Lucidity, EDreamScalingGrade::D);
	Bubbles->LucidityCost = 6.f;
	Bubbles->StaminaCost = 10.f;
	Bubbles->KnockbackForce = 1100.f;
	Bubbles->HeavyKnockbackMultiplier = 1.6f;
	Bubbles->PoiseDamage = 25.f;
	Bubbles->HitDelay = 0.3f;
	Bubbles->Recovery = 0.6f;
	Bubbles->ProjectileSpeed = 700.f;
	Bubbles->ProjectileScale = 1.8f;
	Bubbles->BlockDamageReduction = 0.3f;
	Bubbles->SpecialAttack = EDreamSpecialAttack::Volley;
	Bubbles->SpecialName = LOCTEXT("BubblesSpecial", "Bubble storm");
	Bubbles->SpecialChargeHits = 3;
	Bubbles->SpecialProjectiles = 7;
	Bubbles->SpecialArcDegrees = 90.f;
	Bubbles->SpecialDamageMultiplier = 0.6f;
	Bubbles->SpecialKnockback = 1500.f;
	Bubbles->SpecialPoiseDamage = 40.f;
	OutWeapons.Add(Bubbles);

	// Linterna: rayos de luz instantáneos y baratos. Escala con Lucidez: la build del soñador lúcido.
	UDreamWeaponData* Flashlight = MakeWeapon(Outer, TEXT("Weapon_Flashlight"), LOCTEXT("Flashlight", "Flashlight"),
		LOCTEXT("FlashlightDesc", "Monsters hate it. Fast beams of light that scale with a clear, lucid mind."),
		EDreamWeaponCategory::Magic, Meshes.Cylinder, FVector(0.08f, 0.08f, 0.3f));
	Flashlight->Weight = 3.f;
	Flashlight->BaseDamage = 70.f;
	Flashlight->Scaling.Add(EDreamStat::Lucidity, EDreamScalingGrade::A);
	Flashlight->Scaling.Add(EDreamStat::Imagination, EDreamScalingGrade::D);
	Flashlight->Requirements.Add(EDreamStat::Lucidity, 14);
	Flashlight->LucidityCost = 5.f;
	Flashlight->StaminaCost = 9.f;
	Flashlight->KnockbackForce = 150.f;
	Flashlight->PoiseDamage = 8.f;
	Flashlight->HitDelay = 0.1f;
	Flashlight->Recovery = 0.35f;
	Flashlight->ProjectileSpeed = 4200.f;
	Flashlight->ProjectileScale = 0.7f;
	Flashlight->BlockDamageReduction = 0.35f;
	Flashlight->SpecialAttack = EDreamSpecialAttack::BigShot;
	Flashlight->SpecialName = LOCTEXT("FlashlightSpecial", "High beam");
	Flashlight->SpecialChargeHits = 4;
	Flashlight->SpecialDamageMultiplier = 2.8f;
	Flashlight->SpecialKnockback = 900.f;
	Flashlight->SpecialPoiseDamage = 50.f;
	OutWeapons.Add(Flashlight);
}

void DreamCatalog::CreateStickers(UObject* Outer, TArray<UDreamStickerData*>& OutStickers)
{
	OutStickers.Add(MakeSticker(Outer, TEXT("Sticker_GoldStar"), LOCTEXT("GoldStar", "Gold star"),
		LOCTEXT("GoldStarDesc", "For good behaviour. Energy weapons hit harder."), FLinearColor(1.f, 0.8f, 0.1f),
		{ FDreamModifier(M::EnergyDamagePct, 0.12f) }));
	OutStickers.Add(MakeSticker(Outer, TEXT("Sticker_SmilingMoon"), LOCTEXT("SmilingMoon", "Smiling moon"),
		LOCTEXT("SmilingMoonDesc", "Glows in the dark. Magic hits harder."), FLinearColor(0.75f, 0.8f, 1.f),
		{ FDreamModifier(M::MagicDamagePct, 0.12f) }));
	OutStickers.Add(MakeSticker(Outer, TEXT("Sticker_Elephant"), LOCTEXT("Elephant", "Elephant"),
		LOCTEXT("ElephantDesc", "Big, grey and pushy. Every hit knocks enemies back further."), FLinearColor(0.6f, 0.6f, 0.7f),
		{ FDreamModifier(M::KnockbackPct, 0.25f) }));
	OutStickers.Add(MakeSticker(Outer, TEXT("Sticker_Anchor"), LOCTEXT("Anchor", "Anchor"),
		LOCTEXT("AnchorDesc", "Kroker stays put. Much harder to push into a hole."), FLinearColor(0.2f, 0.3f, 0.6f),
		{ FDreamModifier(M::KnockbackResistance, 0.2f) }));
	OutStickers.Add(MakeSticker(Outer, TEXT("Sticker_Turtle"), LOCTEXT("Turtle", "Turtle"),
		LOCTEXT("TurtleDesc", "Slow and steady. More poise before the guard breaks."), FLinearColor(0.3f, 0.7f, 0.35f),
		{ FDreamModifier(M::MaxPoise, 25.f) }));
	OutStickers.Add(MakeSticker(Outer, TEXT("Sticker_Lightning"), LOCTEXT("Lightning", "Lightning bolt"),
		LOCTEXT("LightningDesc", "Stamina recovers faster."), FLinearColor(1.f, 0.95f, 0.2f),
		{ FDreamModifier(M::StaminaRegenPct, 0.2f) }));
	OutStickers.Add(MakeSticker(Outer, TEXT("Sticker_Cloud"), LOCTEXT("Cloud", "Little cloud"),
		LOCTEXT("CloudDesc", "A calm, fluffy thought. Lucidity slowly comes back on its own."), FLinearColor(0.9f, 0.95f, 1.f),
		{ FDreamModifier(M::LucidityRegen, 1.f), FDreamModifier(M::MaxLucidityPct, 0.1f) }));
	OutStickers.Add(MakeSticker(Outer, TEXT("Sticker_Heart"), LOCTEXT("Heart", "Heart"),
		LOCTEXT("HeartDesc", "Someone loves Kroker very much. More max health."), FLinearColor(1.f, 0.3f, 0.4f),
		{ FDreamModifier(M::MaxHealthPct, 0.08f) }));
	OutStickers.Add(MakeSticker(Outer, TEXT("Sticker_Feather"), LOCTEXT("Feather", "Feather"),
		LOCTEXT("FeatherDesc", "Everything feels lighter. More equip load."), FLinearColor(0.95f, 0.95f, 0.85f),
		{ FDreamModifier(M::EquipLoad, 12.f) }));
	OutStickers.Add(MakeSticker(Outer, TEXT("Sticker_BlackCat"), LOCTEXT("BlackCat", "Black cat"),
		LOCTEXT("BlackCatDesc", "Looks a lot like a certain mysterious cat. Ripostes after a parry hurt much more."), FLinearColor(0.15f, 0.12f, 0.2f),
		{ FDreamModifier(M::RiposteDamage, 1.f) }));
	OutStickers.Add(MakeSticker(Outer, TEXT("Sticker_Dinosaur"), LOCTEXT("Dinosaur", "Dinosaur"),
		LOCTEXT("DinosaurDesc", "Rawr. Breaks guards faster."), FLinearColor(0.4f, 0.75f, 0.3f),
		{ FDreamModifier(M::PoiseDamagePct, 0.25f) }));
	OutStickers.Add(MakeSticker(Outer, TEXT("Sticker_Rainbow"), LOCTEXT("Rainbow", "Rainbow"),
		LOCTEXT("RainbowDesc", "The special attack charges with one hit less and hits a bit harder."), FLinearColor(0.9f, 0.5f, 0.9f),
		{ FDreamModifier(M::SpecialChargeHits, 1.f), FDreamModifier(M::SpecialDamagePct, 0.1f) }));
	OutStickers.Add(MakeSticker(Outer, TEXT("Sticker_Drop"), LOCTEXT("Drop", "Water drop"),
		LOCTEXT("DropDesc", "Eye drops heal more."), FLinearColor(0.4f, 0.7f, 1.f),
		{ FDreamModifier(M::EyeDropHealPct, 0.25f) }));
	OutStickers.Add(MakeSticker(Outer, TEXT("Sticker_PirateSkull"), LOCTEXT("PirateSkull", "Pirate skull"),
		LOCTEXT("PirateSkullDesc", "Arr. Deal much more damage, but take more too."), FLinearColor(0.9f, 0.9f, 0.9f),
		{ FDreamModifier(M::AllDamagePct, 0.2f), FDreamModifier(M::DamageTakenPct, 0.2f) }));
	OutStickers.Add(MakeSticker(Outer, TEXT("Sticker_Ghost"), LOCTEXT("Ghost", "Ghost"),
		LOCTEXT("GhostDesc", "Boo. Rolls stay invulnerable a little longer."), FLinearColor(0.85f, 0.9f, 1.f),
		{ FDreamModifier(M::DodgeInvulnerability, 0.06f) }));
	OutStickers.Add(MakeSticker(Outer, TEXT("Sticker_Shield"), LOCTEXT("Shield", "Shield"),
		LOCTEXT("ShieldDesc", "Blocking stops more damage."), FLinearColor(0.7f, 0.55f, 0.3f),
		{ FDreamModifier(M::BlockReduction, 0.12f) }));
	OutStickers.Add(MakeSticker(Outer, TEXT("Sticker_Snail"), LOCTEXT("Snail", "Snail"),
		LOCTEXT("SnailDesc", "Attacks cost less stamina, but are a little slower."), FLinearColor(0.8f, 0.6f, 0.4f),
		{ FDreamModifier(M::StaminaCostPct, -0.2f), FDreamModifier(M::AttackSpeedPct, -0.08f) }));
	OutStickers.Add(MakeSticker(Outer, TEXT("Sticker_Pencil"), LOCTEXT("Pencil", "Pencil"),
		LOCTEXT("PencilDesc", "Every hit restores a bit of lucidity, and magic costs less."), FLinearColor(1.f, 0.75f, 0.2f),
		{ FDreamModifier(M::LucidityOnHit, 2.f), FDreamModifier(M::LucidityCostPct, -0.1f) }));
}

void DreamCatalog::CreateExtraPajamas(UObject* Outer, TArray<UDreamPajamaData*>& OutPajamas)
{
	OutPajamas.Add(MakePajama(Outer, TEXT("Pajama_Dinosaur"), LOCTEXT("DinoPajama", "Dinosaur onesie"),
		LOCTEXT("DinoPajamaDesc", "With a little tail. Very hard to push around."),
		0.15f, 20.f, 0.25f, 9.f, FLinearColor(0.35f, 0.7f, 0.3f),
		{ FDreamModifier(M::EnergyAbsorption, 0.05f) }));
	OutPajamas.Add(MakePajama(Outer, TEXT("Pajama_Astronaut"), LOCTEXT("AstronautPajama", "Astronaut suit"),
		LOCTEXT("AstronautPajamaDesc", "A costume from last carnival. Heavy, but almost nothing gets through."),
		0.22f, 45.f, 0.15f, 15.f, FLinearColor(0.9f, 0.9f, 0.92f),
		{ FDreamModifier(M::MagicAbsorption, 0.1f) }));
	OutPajamas.Add(MakePajama(Outer, TEXT("Pajama_Superhero"), LOCTEXT("SuperheroPajama", "Superhero pajamas"),
		LOCTEXT("SuperheroPajamaDesc", "The cape makes you hit harder. That's just science."),
		0.08f, 5.f, 0.f, 3.f, FLinearColor(0.9f, 0.2f, 0.25f),
		{ FDreamModifier(M::EnergyDamagePct, 0.08f), FDreamModifier(M::StaminaRegenPct, 0.1f) }));
	OutPajamas.Add(MakePajama(Outer, TEXT("Pajama_GrandpaRobe"), LOCTEXT("GrandpaRobe", "Grandpa's robe"),
		LOCTEXT("GrandpaRobeDesc", "Smells of old books and peppermint. Good for daydreaming."),
		0.08f, 10.f, 0.05f, 5.f, FLinearColor(0.55f, 0.3f, 0.25f),
		{ FDreamModifier(M::MagicAbsorption, 0.15f), FDreamModifier(M::LucidityRegen, 0.8f), FDreamModifier(M::MagicDamagePct, 0.06f) }));
}

#undef LOCTEXT_NAMESPACE
