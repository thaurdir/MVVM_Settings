// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonInputTypeEnum.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "UObject/ObjectKey.h"
#include "SettingsMenuSubsystem.generated.h"

class USettingViewModelBase;
class USettingsViewModel;

/**
 * Owns the one root settings viewmodel that every settings view binds to (the full settings screen, quick settings,
 * and brightness calibration), so a change made in one view shows in the others.
 */
UCLASS()
class MVVM_SETTINGS_API USettingsMenuSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	static USettingsMenuSubsystem* Get(const ULocalPlayer* LocalPlayer);

	// Created the first time it's asked for, from the saved settings
	USettingsViewModel* GetSettingsViewModel();

private:
	using FSettingHandler = void (USettingsMenuSubsystem::*)(USettingViewModelBase*);

	void CreateSettingsViewModel();

	// Calls Handler when Setting changes, or on Apply instead if the setting has no live preview
	void BindPreview(USettingViewModelBase* Setting, FSettingHandler Handler);
	void HandlePreviewedSettingChanged(USettingViewModelBase* Setting);
	void HandleSettingsApplied(const TArray<USettingViewModelBase*>& ChangedSettings);

	void HandleInputMethodChanged(ECommonInputType InputType);
	void HandleBrightnessChanged(USettingViewModelBase* Setting);
	void HandleButtonPromptsChanged(USettingViewModelBase* Setting);
	void HandleLanguageChanged(USettingViewModelBase* Setting);
	void HandleTextSizeChanged(USettingViewModelBase* Setting);
	void HandleVolumeChanged(USettingViewModelBase* Setting);

	UPROPERTY(Transient)
	TObjectPtr<USettingsViewModel> SettingsViewModel;

	// The settings applied outside the menu, and what applies each one
	TMap<TObjectKey<USettingViewModelBase>, FSettingHandler> PreviewHandlers;
};
