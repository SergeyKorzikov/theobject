using UnrealBuildTool;

public class TheObjectEditor : ModuleRules
{
	public TheObjectEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "UnrealEd", "AssetRegistry", "ImageWrapper", "Json", "MeshDescription", "StaticMeshDescription", "RenderCore", "RHI",
			"TheObject", "TOMath4", "TOWorld4", "TOSim", "TOView"
		});
	}
}
