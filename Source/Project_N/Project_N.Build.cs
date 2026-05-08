// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Project_N : ModuleRules
{
	public Project_N(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicIncludePaths.AddRange(new string[] 
		{

        });

		PublicDependencyModuleNames.AddRange(new string[] 
		{ 
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
			"NeonCore", "Niagara","NetCore","OnlineSubsystem", "OnlineSubsystemUtils",
			"GameplayTags", "AIModule" , "NavigationSystem","UMG","Slate", "SlateCore",
            "LevelSequence", "MovieScene", "MoviePlayer", "Steamworks",
        });

		PrivateDependencyModuleNames.AddRange(new string[] 
		{

		});

        DynamicallyLoadedModuleNames.Add("OnlineSubsystemSteam");


        // Uncomment if you are using Slate UI
        // PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

        // Uncomment if you are using online features
        // PrivateDependencyModuleNames.Add("OnlineSubsystem");

        // To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
    }
}
