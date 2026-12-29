using UnrealBuildTool;

public class TFG_3DGS_MarioBG : ModuleRules
{
	public TFG_3DGS_MarioBG(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });

		// Gaussians y GaussiansRenderer son módulos del plugin StarLightGS (GetGaussianCount).
		PrivateDependencyModuleNames.AddRange(new string[] { "InputCore", "RenderCore", "Slate", "SlateCore", "RHI", "GameplayTags", "Gaussians", "GaussiansRenderer" });

		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PublicSystemLibraries.Add("dxgi.lib"); // GetUsedVRAM
		}
	}
}
