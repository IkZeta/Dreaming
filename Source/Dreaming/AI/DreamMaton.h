#pragma once

#include "CoreMinimal.h"
#include "AI/DreamPatternEnemy.h"
#include "DreamMaton.generated.h"

/**
 * Matón: grandullón con capucha y puños enormes. Lento, muy avisado y con mucho aguante.
 * Su gracia está en los agujeros: rodea a Kroker para dejarlo de espaldas a uno y lo empuja dentro.
 * - Directo: puñetazo rápido que puede encadenar el Mazazo.
 * - Mazazo: golpe enorme con súper armadura (no se le corta pegándole).
 * - Empujón a dos manos: poco daño y muchísimo empuje. Lo prefiere si hay un agujero detrás de Kroker.
 * - Pisotón: los dos puños contra el suelo, golpea alrededor; después se queda expuesto.
 * - Embestida de hombro desde lejos.
 */
UCLASS(Blueprintable)
class DREAMING_API ADreamMaton : public ADreamPatternEnemy
{
	GENERATED_BODY()

public:
	ADreamMaton();
};
