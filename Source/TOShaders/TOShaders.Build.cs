using UnrealBuildTool;

// Publishes the project shader folder before the first material is compiled.
public class TOShaders : ModuleRules
{
	public TOShaders(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.NoPCHs;
		PrivateDependencyModuleNames.AddRange(new string[] { "Core", "Projects", "RenderCore" });
	}
}
