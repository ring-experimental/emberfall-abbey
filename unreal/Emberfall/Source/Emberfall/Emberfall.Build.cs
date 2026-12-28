using UnrealBuildTool;

public class Emberfall : ModuleRules
{
	public Emberfall(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "AIModule", "NavigationSystem", "RHI", "UMG", "Slate", "SlateCore", "Niagara", "Json", "JsonUtilities" });
	}
}
