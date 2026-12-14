// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "ViewModels/SettingViewModelBase.h"
#include "SettingsTabViewModelBase.generated.h"

class USettingsGameUserSettings;

/**
 * Base class for one tab of the settings menu. A tab owns its setting (row) viewmodels.
 *
 * Subclasses expose each setting as its own FieldNotify property so a tab widget can bind
 * row widgets to them by name. All settings are also kept in the Settings array, which code
 * uses to check or revert the whole tab, and which a ListView could display directly.
 */
UCLASS(Abstract, BlueprintType)
class MVVM_SETTINGS_API USettingsTabViewModelBase : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	// Creates the tab's settings. Called once by the owner, before LoadFromSettings
	virtual void Initialize() PURE_VIRTUAL(USettingsTabViewModelBase::Initialize, );

	// Sets the tab's values from the user settings. Doesn't change the baselines
	virtual void LoadFromSettings(const USettingsGameUserSettings& UserSettings) PURE_VIRTUAL(USettingsTabViewModelBase::LoadFromSettings, );

	// Writes the tab's values to the user settings. Doesn't apply or save them
	virtual void SaveToSettings(USettingsGameUserSettings& UserSettings) const PURE_VIRTUAL(USettingsTabViewModelBase::SaveToSettings, );

	// Sets the tab's values to their defaults. Loads them from Defaults unless the tab's settings are saved somewhere else
	virtual void ResetToDefaults(const USettingsGameUserSettings& Defaults) { LoadFromSettings(Defaults); }

	bool IsDirty() const;
	void RevertToBaseline();
	void CommitBaseline();

	const FText& GetDisplayName() const { return DisplayName; }
	const FName& GetTabNameId() const { return TabNameId; }

	const TArray<TObjectPtr<USettingViewModelBase>>& GetSettings() const { return Settings; }

protected:
	// Creates a setting owned by this tab and registers it in Settings
	template <typename TSetting>
	TSetting* CreateSetting(const FText& DisplayName)
	{
		TSetting* Setting = NewObject<TSetting>(this);
		Setting->SetDisplayName(DisplayName);
		Settings.Add(Setting);
		return Setting;
	}
	
	void SetDisplayName(const FText& NewDisplayName)
	{
		UE_MVVM_SET_PROPERTY_VALUE(DisplayName, NewDisplayName);
	}
	
	void SetTabNameId(const FName& NewTabNameId)
	{
		UE_MVVM_SET_PROPERTY_VALUE(TabNameId, NewTabNameId);
	}

private:
	UPROPERTY(BlueprintReadOnly, FieldNotify, Getter, Category = "Setting", meta = (AllowPrivateAccess))
	FText DisplayName;
	
	UPROPERTY(BlueprintReadOnly, FieldNotify, Getter, Category = "Setting", meta = (AllowPrivateAccess))
	FName TabNameId;
	
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Settings", meta = (AllowPrivateAccess))
	TArray<TObjectPtr<USettingViewModelBase>> Settings;
};
