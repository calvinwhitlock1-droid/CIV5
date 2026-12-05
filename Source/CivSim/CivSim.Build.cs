using UnrealBuildTool;

// CivSim: engine-independent game state and rules.
// Plain C++ only. Do NOT add Engine, UMG, Slate, or any other Unreal module
// here. Those belong in CivView. See Docs/README.md (module dependency rule).
public class CivSim : ModuleRules
{
	public CivSim(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	}
}
