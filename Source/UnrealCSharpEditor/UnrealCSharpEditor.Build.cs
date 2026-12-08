// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class UnrealCSharpEditor : ModuleRules
{
	public UnrealCSharpEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		
		PublicIncludePaths.AddRange(
			new string[] {
				// ... add public include paths required here ...
			}
			);
				
		
		PrivateIncludePaths.AddRange(
			new string[] {
				// ... add other private include paths required here ...
			}
			);
			
		
		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"UnrealEd"
				// ... add other public dependencies that you statically link with here ...
			}
			);
			
		
		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"Projects",
				"InputCore",
				"ToolMenus",
				"CoreUObject",
				"Engine",
				"Slate",
				"SlateCore",
				"RenderCore",
				"RHI",
				"MainFrame",
				"DesktopPlatform",
				"EditorStyle",
				"DeveloperToolSettings",
				"ContentBrowserData",
				"UMG",
				"GameProjectGeneration",
				"AppFramework",
				"ToolWidgets",
				"ClassViewer",
				"UMGEditor",
				"TargetPlatform",
				"GameplayTags",
				"PropertyEditor",
				"AssetRegistry",
				"Kismet",
				"Settings",
				"DirectoryWatcher",
				"CollectionManager",
				"BlueprintGraph",
				"GraphEditor",
				"KismetCompiler",
				"UnrealCSharp",
				"ScriptCodeGenerator",
				"Compiler",
				"UnrealCSharpCore",
				"CrossVersion",
				// ... add private dependencies that you statically link with here ...	
			}
			);
		
		
		DynamicallyLoadedModuleNames.AddRange(
			new string[]
			{
				// ... add any modules that your module loads dynamically here ...
			}
			);
	}
}
