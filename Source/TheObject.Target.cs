using UnrealBuildTool;
using System.Collections.Generic;

public class TheObjectTarget : TargetRules
{
	public TheObjectTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V2;
		ExtraModuleNames.AddRange(new string[] { "TOShaders", "TheObject" });
	}
}
