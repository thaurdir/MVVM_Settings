// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;

// Automation tests for the viewmodels. Editor-only, so the tests never ship with the game
public class MVVM_SettingsTests : ModuleRules
{
	public MVVM_SettingsTests(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"FieldNotification",
			"InputCore",
			"ModelViewViewModel",
			"MVVM_Settings"
		});
	}
}
