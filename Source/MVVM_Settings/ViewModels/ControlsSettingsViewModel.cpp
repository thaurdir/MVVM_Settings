// Fill out your copyright notice in the Description page of Project Settings.

#include "ViewModels/ControlsSettingsViewModel.h"

#include "Settings/SettingsGameUserSettings.h"
#include "Settings/SettingsText.h"
#include "ViewModels/OptionSettingViewModel.h"
#include "ViewModels/SliderSettingViewModel.h"
#include "ViewModels/ToggleSettingViewModel.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ControlsSettingsViewModel)

void UControlsSettingsViewModel::Initialize()
{
	SetDisplayName(SETTINGS_TEXT("ControlsTabDisplayName"));
	SetTabNameId("ControlsSettings");

	LookSensitivity = CreateSetting<USliderSettingViewModel>(SETTINGS_TEXT("LookSensitivity"));
	LookSensitivity->Configure(0.1f, 5.0f, 0.1f, 1.0f, ESliderValueFormat::Decimal);

	InvertY = CreateSetting<UToggleSettingViewModel>(SETTINGS_TEXT("InvertY"));
	InvertY->Configure(false);

	Vibration = CreateSetting<UToggleSettingViewModel>(SETTINGS_TEXT("Vibration"));
	Vibration->Configure(true);

	ButtonPrompts = CreateSetting<UOptionSettingViewModel>(SETTINGS_TEXT("ButtonPrompts"));
	ButtonPrompts->Configure(
		{
			SETTINGS_TEXT("ButtonPromptsAuto"),
			SETTINGS_TEXT("ButtonPromptsXbox"),
			SETTINGS_TEXT("ButtonPromptsPlayStation"),
			SETTINGS_TEXT("ButtonPromptsNintendo")
		},
		static_cast<int32>(ESettingsButtonPrompts::Auto));
}

void UControlsSettingsViewModel::LoadFromSettings(const USettingsGameUserSettings& UserSettings)
{
	LookSensitivity->SetValue(UserSettings.LookSensitivity);
	InvertY->SetValue(UserSettings.bInvertY);
	Vibration->SetValue(UserSettings.bVibration);
	ButtonPrompts->SetSelectedIndex(static_cast<int32>(UserSettings.ButtonPrompts));
}

void UControlsSettingsViewModel::SaveToSettings(USettingsGameUserSettings& UserSettings) const
{
	UserSettings.LookSensitivity = LookSensitivity->GetValue();
	UserSettings.bInvertY = InvertY->GetValue();
	UserSettings.bVibration = Vibration->GetValue();
	UserSettings.ButtonPrompts = static_cast<ESettingsButtonPrompts>(ButtonPrompts->GetSelectedIndex());
}

void UControlsSettingsViewModel::SetUsingGamepad(bool bUsingGamepad)
{
	// Vibration and Button Prompts only affect gamepads, so they're only editable while one is in use
	Vibration->SetIsEditable(bUsingGamepad);
	ButtonPrompts->SetIsEditable(bUsingGamepad);
}

