using UnrealBuildTool;
public class QuietDistrict : ModuleRules
{
	public QuietDistrict(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs; bUseUnity = false; PublicIncludePaths.Add(ModuleDirectory); PublicIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, "Core"));
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "UMG", "Slate", "SlateCore", "Json", "JsonUtilities", "NavigationSystem", "RenderCore", "RHI", "AssetRegistry" });
	}
}
