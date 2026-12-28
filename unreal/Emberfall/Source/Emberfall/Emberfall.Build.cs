using UnrealBuildTool;

public class Emberfall : ModuleRules
{
	public Emberfall(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "InputDevice", "ApplicationCore", "EnhancedInput", "AIModule", "NavigationSystem", "RHI", "UMG", "ProceduralMeshComponent", "Slate", "SlateCore", "Niagara", "Json", "JsonUtilities", "AssetRegistry" });
	}
}
