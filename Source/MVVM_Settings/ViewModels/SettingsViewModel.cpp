// Fill out your copyright notice in the Description page of Project Settings.

#include "ViewModels/SettingsViewModel.h"

#include "Settings/SettingsGameUserSettings.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "ProfilingDebugging/MiscTrace.h"
#include "ViewModels/AccessibilitySettingsViewModel.h"
#include "ViewModels/AudioSettingsViewModel.h"
#include "ViewModels/ControlsSettingsViewModel.h"
#include "ViewModels/GraphicsSettingsViewModel.h"
#include "ViewModels/KeyBindingsSettingsViewModel.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingsViewModel)

DEFINE_LOG_CATEGORY_STATIC(LogSettingsViewModel, Log, All);

void USettingsViewModel::Initialize()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(USettingsViewModel::Initialize);
	Graphics = NewObject<UGraphicsSettingsViewModel>(this);
	Audio = NewObject<UAudioSettingsViewModel>(this);
	Controls = NewObject<UControlsSettingsViewModel>(this);
	Accessibility = NewObject<UAccessibilitySettingsViewModel>(this);
	KeyBindings = NewObject<UKeyBindingsSettingsViewModel>(this);

	const USettingsGameUserSettings* UserSettings = USettingsGameUserSettings::Get();
	if (!UserSettings)
	{
		UE_LOG(LogSettingsViewModel, Warning, TEXT("GameUserSettingsClassName isn't set to USettingsGameUserSettings. Settings show defaults and can't be saved."));
	}

	for (USettingsTabViewModelBase* Tab : GetTabs())
	{
		Tab->Initialize();
		if (UserSettings)
		{
			Tab->LoadFromSettings(*UserSettings);
		}
		Tab->CommitBaseline();

		for (USettingViewModelBase* Setting : Tab->GetSettings())
		{
			Setting->OnValueChanged.AddUObject(this, &ThisClass::HandleSettingValueChanged);
		}
	}

	RefreshUnsavedChanges();
}

void USettingsViewModel::ApplyChanges()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(USettingsViewModel::ApplyChanges);
	TRACE_BOOKMARK(TEXT("Settings: apply"));
	USettingsGameUserSettings* UserSettings = USettingsGameUserSettings::Get();
	if (!UserSettings)
	{
		UE_LOG(LogSettingsViewModel, Error, TEXT("Can't apply settings: GameUserSettingsClassName isn't set to USettingsGameUserSettings."));
		return;
	}

	// Collected before the baselines move, which clears every setting's changes
	const TArray<USettingViewModelBase*> ChangedSettings = GetChangedSettings();

	for (const USettingsTabViewModelBase* Tab : GetTabs())
	{
		Tab->SaveToSettings(*UserSettings);
	}

	// Applies resolution and scalability settings, then saves GameUserSettings.ini.
	UserSettings->ApplySettings(false);

	for (USettingsTabViewModelBase* Tab : GetTabs())
	{
		Tab->CommitBaseline();
	}
	RefreshUnsavedChanges();

	OnSettingsApplied.Broadcast(ChangedSettings);
}

TArray<USettingViewModelBase*> USettingsViewModel::GetChangedSettings() const
{
	TArray<USettingViewModelBase*> ChangedSettings;
	for (const USettingsTabViewModelBase* Tab : GetTabs())
	{
		for (USettingViewModelBase* Setting : Tab->GetSettings())
		{
			if (Setting->IsDirty())
			{
				ChangedSettings.Add(Setting);
			}
		}
	}
	return ChangedSettings;
}

void USettingsViewModel::RevertChanges()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(USettingsViewModel::RevertChanges);
	TRACE_BOOKMARK(TEXT("Settings: revert"));
	for (USettingsTabViewModelBase* Tab : GetTabs())
	{
		Tab->RevertToBaseline();
	}
	RefreshUnsavedChanges();
}

void USettingsViewModel::ResetToDefaults()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(USettingsViewModel::ResetToDefaults);
	TRACE_BOOKMARK(TEXT("Settings: reset to defaults"));
	// A temporary settings object holding the defaults, so the tabs can load from it like from saved settings.
	USettingsGameUserSettings* Defaults = NewObject<USettingsGameUserSettings>(GetTransientPackage());
	Defaults->SetToDefaults();

	for (USettingsTabViewModelBase* Tab : GetTabs())
	{
		Tab->ResetToDefaults(*Defaults);
	}
	RefreshUnsavedChanges();
}

void USettingsViewModel::HandleSettingValueChanged(USettingViewModelBase* Setting)
{
	RefreshUnsavedChanges();
}

void USettingsViewModel::RefreshUnsavedChanges()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(USettingsViewModel::RefreshUnsavedChanges);
	// Compares against baselines instead of just setting a flag, so changing a setting
	// back to its original value clears the unsaved state.
	bool bAnyDirty = false;
	for (const USettingsTabViewModelBase* Tab : GetTabs())
	{
		if (Tab->IsDirty())
		{
			bAnyDirty = true;
			break;
		}
	}

	UE_MVVM_SET_PROPERTY_VALUE(bHasUnsavedChanges, bAnyDirty);
}

USettingsTabViewModelBase* USettingsViewModel::FindTabByNameId(FName TabNameId) const
{
	for (USettingsTabViewModelBase* Tab : GetTabs())
	{
		if (Tab && Tab->GetTabNameId() == TabNameId)
		{
			return Tab;
		}
	}
	return nullptr;
}

TArray<USettingsTabViewModelBase*, TInlineAllocator<5>> USettingsViewModel::GetTabs() const
{
	return { Graphics, Audio, Controls, Accessibility, KeyBindings };
}
