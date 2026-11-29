#include "Core/DreamTypes.h"

#define LOCTEXT_NAMESPACE "DreamStats"

FText DreamStats::GetStatDisplayName(EDreamStat Stat)
{
	switch (Stat)
	{
	case EDreamStat::Vitality:		return LOCTEXT("Vitality", "Vitality");
	case EDreamStat::Endurance:		return LOCTEXT("Endurance", "Endurance");
	case EDreamStat::Strength:		return LOCTEXT("Strength", "Strength");
	case EDreamStat::Dexterity:		return LOCTEXT("Dexterity", "Dexterity");
	case EDreamStat::Imagination:	return LOCTEXT("Imagination", "Imagination");
	case EDreamStat::Lucidity:		return LOCTEXT("Lucidity", "Lucidity");
	default:						return FText::GetEmpty();
	}
}

#undef LOCTEXT_NAMESPACE
