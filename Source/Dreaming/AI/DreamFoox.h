#pragma once

#include "CoreMinimal.h"
#include "AI/DreamPatternEnemy.h"
#include "DreamFoox.generated.h"

/**
 * Foox: el enemigo flojo del principio. Rápido y nervioso, ataca en manada.
 * - Mordisco (rápido) que a veces encadena un segundo.
 * - Abalanzarse: salto corto desde media distancia (muy avisado).
 * - Esquiva hacia atrás cuando Kroker empieza a atacar cerca, y contraataca.
 * - Golpea y se aparta: nunca se queda pegado.
 * Cualquier golpe le corta el ataque.
 */
UCLASS(Blueprintable)
class DREAMING_API ADreamFoox : public ADreamPatternEnemy
{
	GENERATED_BODY()

public:
	ADreamFoox();
};
