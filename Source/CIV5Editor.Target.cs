using UnrealBuildTool;
using System.Collections.Generic;

public class CIV5EditorTarget : TargetRules
{
	public CIV5EditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "CivSim", "CivView" });
	}
}
