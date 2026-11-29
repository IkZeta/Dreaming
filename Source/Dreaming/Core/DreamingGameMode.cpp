#include "Core/DreamingGameMode.h"

#include "Characters/DreamPlayerCharacter.h"

ADreamingGameMode::ADreamingGameMode()
{
	// En el editor se recomienda crear un Blueprint hijo de ADreamPlayerCharacter
	// con su malla y animaciones, y ponerlo aquí desde un BP_DreamingGameMode.
	DefaultPawnClass = ADreamPlayerCharacter::StaticClass();
}

void ADreamingGameMode::ResetWorld()
{
	OnWorldReset.Broadcast();
}
