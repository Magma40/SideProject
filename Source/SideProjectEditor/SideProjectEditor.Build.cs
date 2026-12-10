using UnrealBuildTool;


public class SideProjectEditor : ModuleRules
{
	public SideProjectEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] 
		{ 
			"Core", 
			"CoreUObject", 
			"Engine", 
			"SideProject",
			"UnrealEd",
			"EditorFramework",
			"BlueprintGraph",
			"KismetCompiler",
			"EditorSubsystem",
			"EditorFramework",
			"Kismet"
		});

		PrivateDependencyModuleNames.AddRange(new string[] 
		{ 
			"UnrealEd" 
		});
	}
}