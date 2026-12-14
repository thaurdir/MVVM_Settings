// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "SettingsViewModel.generated.h"

class UAccessibilitySettingsViewModel;
class UAudioSettingsViewModel;
class UControlsSettingsViewModel;
class UGraphicsSettingsViewModel;
class UKeyBindingsSettingsViewModel;
class USettingViewModelBase;
class USettingsTabViewModelBase;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnSettingsApplied, const TArray<USettingViewModelBase*>& /*ChangedSettings*/);

/**
 * Root viewmodel for the settings screen. Owns one viewmodel per tab and tracks whether
 * any setting differs from its last applied value.
 */
UCLASS(BlueprintType, DisplayName = "Settings Viewmodel")
class MVVM_SETTINGS_API USettingsViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	// Creates and initializes the tab viewmodels. Call once, before handing this to a view
	void Initialize();

	UGraphicsSettingsViewModel* GetGraphics() const { return Graphics; }
	UAudioSettingsViewModel* GetAudio() const { return Audio; }
	UControlsSettingsViewModel* GetControls() const { return Controls; }
	UAccessibilitySettingsViewModel* GetAccessibility() const { return Accessibility; }
	UKeyBindingsSettingsViewModel* GetKeyBindings() const { return KeyBindings; }

	bool HasUnsavedChanges() const { return bHasUnsavedChanges; }

	// Every setting that differs from its last applied value
	TArray<USettingViewModelBase*> GetChangedSettings() const;
	
	FOnSettingsApplied OnSettingsApplied;
	
	UFUNCTION(BlueprintPure, Category = "Settings")
	USettingsTabViewModelBase* FindTabByNameId(FName TabNameId) const;

	// Writes every tab to the user settings, applies them, and saves GameUserSettings.ini
	UFUNCTION(BlueprintCallable, Category = "Settings")
	void ApplyChanges();

	// Returns every setting to its last applied value
	UFUNCTION(BlueprintCallable, Category = "Settings")
	void RevertChanges();

	// Sets every setting to its default. Like any other edit, it isn't saved until ApplyChanges
	UFUNCTION(BlueprintCallable, Category = "Settings")
	void ResetToDefaults();

private:
	void HandleSettingValueChanged(USettingViewModelBase* Setting);
	void RefreshUnsavedChanges();

	TArray<USettingsTabViewModelBase*, TInlineAllocator<5>> GetTabs() const;

	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Settings", meta = (AllowPrivateAccess))
	TObjectPtr<UGraphicsSettingsViewModel> Graphics;

	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Settings", meta = (AllowPrivateAccess))
	TObjectPtr<UAudioSettingsViewModel> Audio;

	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Settings", meta = (AllowPrivateAccess))
	TObjectPtr<UControlsSettingsViewModel> Controls;

	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Settings", meta = (AllowPrivateAccess))
	TObjectPtr<UAccessibilitySettingsViewModel> Accessibility;

	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Settings", meta = (AllowPrivateAccess))
	TObjectPtr<UKeyBindingsSettingsViewModel> KeyBindings;

	// True while any setting differs from its baseline
	UPROPERTY(BlueprintReadOnly, FieldNotify, Getter = "HasUnsavedChanges", Category = "Settings", meta = (AllowPrivateAccess))
	bool bHasUnsavedChanges = false;
};
