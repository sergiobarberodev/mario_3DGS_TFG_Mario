using UnrealBuildTool;

public class TFG_3DGS_MarioBGTarget : TargetRules
{
	public TFG_3DGS_MarioBGTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V6;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
		ExtraModuleNames.Add("TFG_3DGS_MarioBG");
	}
}
