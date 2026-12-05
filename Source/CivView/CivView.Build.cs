using UnrealBuildTool;

// CivView: Unreal rendering, input, and UI layer.
// Depends on CivSim for all game state and rules. CivView must never be
// depended on by CivSim.
public class CivView : ModuleRules
{
	public CivView(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"CivSim",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"UMG",
			"Slate",
			"SlateCore",
		});
	}
}
