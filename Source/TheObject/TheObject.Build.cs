using UnrealBuildTool;

public class TheObject : ModuleRules
{
	public TheObject(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "ApplicationCore", "Slate", "SlateCore", "RenderCore", "RHI",
			"TOMath4", "TOWorld4", "TOSim", "TOView"
		});
	}
}
