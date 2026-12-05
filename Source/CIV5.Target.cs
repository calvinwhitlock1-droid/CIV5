using UnrealBuildTool;
using System.Collections.Generic;

public class CIV5Target : TargetRules
{
	public CIV5Target(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "CivSim", "CivView" });
	}
}
