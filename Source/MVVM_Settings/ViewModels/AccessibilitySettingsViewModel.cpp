// Fill out your copyright notice in the Description page of Project Settings.

#include "ViewModels/AccessibilitySettingsViewModel.h"

#include "Settings/SettingsGameUserSettings.h"
#include "Settings/SettingsLanguageSubsystem.h"
#include "Settings/SettingsText.h"
#include "ViewModels/OptionSettingViewModel.h"
#include "ViewModels/ToggleSettingViewModel.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AccessibilitySettingsViewModel)

void UAccessibilitySettingsViewModel::Initialize()
{
	SetDisplayName(SETTINGS_TEXT("AccessibilityTabDisplayName"));
	SetTabNameId("AccessibilitySettings");

	Language = CreateSetting<UOptionSettingViewModel>(SETTINGS_TEXT("Language"));
	ConfigureLanguages(USettingsLanguageSubsystem::GetAvailableCultures());
	// Like most games, the language only changes on Apply, so the whole menu doesn't switch while browsing the list
	Language->SetLivePreview(false);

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

void UAccessibilitySettingsViewModel::ConfigureLanguages(const TArray<FString>& InCultures)
{
	LanguageCultures = InCultures;

	TArray<FText> Options;
	for (const FString& Culture : LanguageCultures)
	{
		Options.Add(USettingsLanguageSubsystem::GetDisplayName(Culture));
	}
	Language->Configure(Options, USettingsLanguageSubsystem::FindDefault(LanguageCultures));
}

FString UAccessibilitySettingsViewModel::GetSelectedLanguage() const
{
	const int32 Index = Language->GetSelectedIndex();
	return LanguageCultures.IsValidIndex(Index) ? LanguageCultures[Index] : FString();
}

void UAccessibilitySettingsViewModel::LoadFromSettings(const USettingsGameUserSettings& UserSettings)
{
	// A saved language that's no longer available, or none saved yet, falls back to the system's
	const int32 LanguageIndex = USettingsLanguageSubsystem::FindBestMatch(UserSettings.Language, LanguageCultures);
	Language->SetSelectedIndex(LanguageIndex != INDEX_NONE ? LanguageIndex : USettingsLanguageSubsystem::FindDefault(LanguageCultures));
	TextSize->SetSelectedIndex(static_cast<int32>(UserSettings.TextSize));
	Subtitles->SetValue(UserSettings.bSubtitles);
	SubtitleBackground->SetValue(UserSettings.bSubtitleBackground);
	ColorblindMode->SetSelectedIndex(static_cast<int32>(UserSettings.ColorblindMode));
}

void UAccessibilitySettingsViewModel::SaveToSettings(USettingsGameUserSettings& UserSettings) const
{
	UserSettings.Language = GetSelectedLanguage();
	UserSettings.TextSize = static_cast<ESettingsTextSize>(TextSize->GetSelectedIndex());
	UserSettings.bSubtitles = Subtitles->GetValue();
	UserSettings.bSubtitleBackground = SubtitleBackground->GetValue();
	UserSettings.ColorblindMode = static_cast<ESettingsColorblindMode>(ColorblindMode->GetSelectedIndex());
}

void UAccessibilitySettingsViewModel::HandleSubtitlesChanged(USettingViewModelBase* Setting)
{
	SubtitleBackground->SetIsEditable(Subtitles->GetValue());
}

