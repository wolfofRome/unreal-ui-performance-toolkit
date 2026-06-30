// Copyright (c) 2026 Vladyslav Guba. Licensed under the MIT License.

using UnrealBuildTool;

public class UIPerformanceToolkit : ModuleRules
{
	public UIPerformanceToolkit(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"UMG",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore",
		});
	}
}
