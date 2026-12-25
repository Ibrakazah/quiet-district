using UnrealBuildTool;
public class QuietDistrictEditorTarget : TargetRules
{
	public QuietDistrictEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor; DefaultBuildSettings = BuildSettingsVersion.Latest; IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("QuietDistrict");
	}
}
