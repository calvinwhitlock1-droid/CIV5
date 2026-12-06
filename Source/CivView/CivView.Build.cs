using UnrealBuildTool;

// CivView: Unreal rendering, input, and UI layer.
// Uses CivSim for all game state and rules. CivView must never be depended on
// by CivSim. CivSim is compiled into this module (Private/CivSimSources.cpp), not
// linked as a separate DLL, so both share one memory allocator.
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
			"InputCore", // mouse and key names for playing the board
		});

		PrivateIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, "..", "CivSim", "Public"));

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"UMG",
			"Slate",
			"SlateCore",
		});
	}
}
