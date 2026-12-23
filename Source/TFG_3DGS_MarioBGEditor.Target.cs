using UnrealBuildTool;

public class TFG_3DGS_MarioBGEditorTarget : TargetRules
{
	public TFG_3DGS_MarioBGEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V6;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
		ExtraModuleNames.Add("TFG_3DGS_MarioBG");
	}
}
