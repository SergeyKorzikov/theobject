using UnrealBuildTool;
using System.Collections.Generic;

public class TheObjectTarget : TargetRules
{
	public TheObjectTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V2;
		ExtraModuleNames.AddRange(new string[] { "TOShaders", "TheObject" });
		if (Target.Platform == UnrealTargetPlatform.Mac)
		{
			// The Mac game is compiled together with the engine: leave out what it never uses.
			BuildEnvironment = TargetBuildEnvironment.Unique;
			bCompileAPEX = false;
			bCompileNvCloth = false;
			bCompileRecast = false;
			bCompileCEF3 = false;
			bCompileWithAccessibilitySupport = false;
			bDisableDebugInfo = true;
			bUseLoggingInShipping = true;
			bBuildAllModules = false;
		}
	}
}
