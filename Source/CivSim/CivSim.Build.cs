using UnrealBuildTool;

// CivSim: engine-independent game state and rules.
// Plain C++ only. Do NOT add Engine, UMG, Slate, or any other Unreal module
// here. Those belong in CivView. See Docs/README.md (module dependency rule).
// This module is not built on its own: CivView compiles the CivSim sources into
// its binary. Do not list CivSim in a target or as a dependency, because a
// separate DLL uses a different memory allocator and crashes the editor.
public class CivSim : ModuleRules
{
	public CivSim(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	}
}
