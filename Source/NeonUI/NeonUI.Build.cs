// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class NeonUI : ModuleRules
{
	public NeonUI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[] 
		{ 
			"Core", "CoreUObject", "Engine", "NeonCore", "InputCore","Project_N"
        });

		PrivateDependencyModuleNames.AddRange(new string[] 
		{
            "UMG", "Slate", "SlateCore"
        });

	}
}
