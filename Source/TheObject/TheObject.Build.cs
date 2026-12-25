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
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			// Only a debug output of Direct3D 12 asks for this library, and a fresh Windows does not have it: load it when it is used.
			PublicDelayLoadDLLs.Add("D3DCOMPILER_43.dll");
		}
	}
}
