using UnrealBuildTool;

// Engine independent C++14. The same sources are compiled by Tools/native and by the engine.
public class TOSim : ModuleRules
{
	public TOSim(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.NoPCHs;
		bEnableExceptions = false;
		bUseRTTI = false;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "TOMath4", "TOWorld4" });
	}
}
