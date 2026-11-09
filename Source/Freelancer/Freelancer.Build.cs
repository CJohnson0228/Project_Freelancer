// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Freelancer : ModuleRules
{
	public Freelancer(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate",
			"SlateCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"Freelancer",
			"Freelancer/Variant_Platforming",
			"Freelancer/Variant_Platforming/Animation",
			"Freelancer/Variant_Combat",
			"Freelancer/Variant_Combat/AI",
			"Freelancer/Variant_Combat/Animation",
			"Freelancer/Variant_Combat/Gameplay",
			"Freelancer/Variant_Combat/Interfaces",
			"Freelancer/Variant_Combat/UI",
			"Freelancer/Variant_SideScrolling",
			"Freelancer/Variant_SideScrolling/AI",
			"Freelancer/Variant_SideScrolling/Gameplay",
			"Freelancer/Variant_SideScrolling/Interfaces",
			"Freelancer/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
