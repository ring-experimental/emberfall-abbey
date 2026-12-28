using UnrealBuildTool;

public class EmberfallEditor : ModuleRules
{
	public EmberfallEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "UnrealEd", "Landscape", "NavigationSystem" });
	}
}
