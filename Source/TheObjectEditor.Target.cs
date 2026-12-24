using UnrealBuildTool;
using System.Collections.Generic;

public class TheObjectEditorTarget : TargetRules
{
	public TheObjectEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V2;
		ExtraModuleNames.AddRange(new string[] { "TOShaders", "TheObject", "TheObjectEditor" });
		// Tools/ci/mac_kit.sh prepares these modules when a Linux machine cooks for macOS
		if (ProjectFile != null && System.IO.Directory.Exists(System.IO.Path.Combine(ProjectFile.Directory.FullName, "Source", "MacKit")))
		{
			ExtraModuleNames.AddRange(new string[] { "MacTargetPlatform", "MacNoEditorTargetPlatform", "MetalShaderFormat" });
		}
		// and Tools/ci/win_kit.sh these when it cooks for Windows
		if (ProjectFile != null && System.IO.Directory.Exists(System.IO.Path.Combine(ProjectFile.Directory.FullName, "Source", "WinKit")))
		{
			ExtraModuleNames.AddRange(new string[] { "WindowsNoEditorTargetPlatform", "ShaderFormatD3D" });
		}
	}
}
