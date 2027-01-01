using UnrealBuildTool;

public class Emberfall : ModuleRules
{
	public Emberfall(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "InputDevice", "ApplicationCore", "EnhancedInput", "AIModule", "NavigationSystem", "RHI", "RenderCore", "UMG", "ProceduralMeshComponent", "Slate", "SlateCore", "PhysicsCore", "Niagara", "CascadeRuntime", "Json", "JsonUtilities", "AssetRegistry" });
		if (Target.Platform == UnrealTargetPlatform.Android) AdditionalPropertiesForReceipt.Add("AndroidPlugin", System.IO.Path.Combine(ModuleDirectory, "Emberfall_UPL.xml")); // which renderer, and the notice for a telephone that has neither
	}
}
