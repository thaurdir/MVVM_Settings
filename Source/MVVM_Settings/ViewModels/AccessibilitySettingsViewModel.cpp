// Fill out your copyright notice in the Description page of Project Settings.

#include "ViewModels/AccessibilitySettingsViewModel.h"

#include "Settings/SettingsGameUserSettings.h"
#include "Settings/SettingsText.h"
#include "ViewModels/OptionSettingViewModel.h"
#include "ViewModels/ToggleSettingViewModel.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AccessibilitySettingsViewModel)

void UAccessibilitySettingsViewModel::Initialize()
{
	SetDisplayName(SETTINGS_TEXT("AccessibilityTabDisplayName"));
	SetTabNameId("AccessibilitySettings");

	// Option order matches ESettingsTextSize and ESettingsColorblindMode
	TextSize = CreateSetting<UOptionSettingViewModel>(SETTINGS_TEXT("TextSize"));
	TextSize->Configure(
		{
			SETTINGS_TEXT("TextSizeSmall"),
			SETTINGS_TEXT("TextSizeDefault"),
			SETTINGS_TEXT("TextSizeLarge"),
			SETTINGS_TEXT("TextSizeExtraLarge")
		},
		1);

	Subtitles = CreateSetting<UToggleSettingViewModel>(SETTINGS_TEXT("Subtitles"));
	Subtitles->Configure(true);

	SubtitleBackground = CreateSetting<UToggleSettingViewModel>(SETTINGS_TEXT("SubtitleBackground"));
	SubtitleBackground->Configure(true);

	ColorblindMode = CreateSetting<UOptionSettingViewModel>(SETTINGS_TEXT("ColorblindMode"));
	ColorblindMode->Configure(
		{
			SETTINGS_TEXT("ColorblindOff"),
			SETTINGS_TEXT("ColorblindDeuteranopia"),
			SETTINGS_TEXT("ColorblindProtanopia"),
			SETTINGS_TEXT("ColorblindTritanopia")
		},
		0);

	Subtitles->OnValueChanged.AddUObject(this, &ThisClass::HandleSubtitlesChanged);
	HandleSubtitlesChanged(Subtitles);
}

void UAccessibilitySettingsViewModel::LoadFromSettings(const USettingsGameUserSettings& UserSettings)
{
	TextSize->SetSelectedIndex(static_cast<int32>(UserSettings.TextSize));
	Subtitles->SetValue(UserSettings.bSubtitles);
	SubtitleBackground->SetValue(UserSettings.bSubtitleBackground);
	ColorblindMode->SetSelectedIndex(static_cast<int32>(UserSettings.ColorblindMode));
}

void UAccessibilitySettingsViewModel::SaveToSettings(USettingsGameUserSettings& UserSettings) const
{
	UserSettings.TextSize = static_cast<ESettingsTextSize>(TextSize->GetSelectedIndex());
	UserSettings.bSubtitles = Subtitles->GetValue();
	UserSettings.bSubtitleBackground = SubtitleBackground->GetValue();
	UserSettings.ColorblindMode = static_cast<ESettingsColorblindMode>(ColorblindMode->GetSelectedIndex());
}

void UAccessibilitySettingsViewModel::HandleSubtitlesChanged(USettingViewModelBase* Setting)
{
	SubtitleBackground->SetIsEditable(Subtitles->GetValue());
}

