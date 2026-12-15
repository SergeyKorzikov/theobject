using UnrealBuildTool;
using System.Collections.Generic;

public class TheObjectEditorTarget : TargetRules
{
	public TheObjectEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V2;
		ExtraModuleNames.AddRange(new string[] { "TOShaders", "TheObject", "TheObjectEditor" });
	}
}
