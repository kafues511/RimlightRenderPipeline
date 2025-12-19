// Copyright © 2024-2025 kafues511 All Rights Reserved.

using System.IO;
using UnrealBuildTool;

public class RimlightRenderPipeline : ModuleRules
{
	public RimlightRenderPipeline(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateIncludePaths.AddRange(
			new string[] {
				Path.Combine(GetModuleDirectory("Renderer"), "Private"),
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"Slate",
				"SlateCore",
				"Projects",
				"RenderCore",
				"Renderer",
				"RHI",
			});
	}
}
