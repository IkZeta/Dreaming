using UnrealBuildTool;

public class Dreaming : ModuleRules
{
	public Dreaming(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"Slate",
			"SlateCore"
		});

		// Permite includes del tipo "Characters/DreamCharacterBase.h"
		PublicIncludePaths.Add(ModuleDirectory);
	}
}
