// Fill out your copyright notice in the Description page of Project Settings.

#include "MVVM_Settings.h"
#include "Modules/ModuleManager.h"
#include "Settings/SettingsText.h"

class FMVVMSettingsModule : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override
	{
		// Registered before any widget loads, so Blueprint references to the table resolve.
		LOCTABLE_FROMFILE_GAME("SettingsStrings", "Settings", "Localization/StringTables/SettingsStrings.csv");
	}

	virtual void ShutdownModule() override
	{
		FStringTableRegistry::Get().UnregisterStringTable(SETTINGS_STRING_TABLE_ID);
	}
};

IMPLEMENT_PRIMARY_GAME_MODULE( FMVVMSettingsModule, MVVM_Settings, "MVVM_Settings" );
