// Fill out your copyright notice in the Description page of Project Settings.

#include "ViewModels/GraphicsSettingsViewModel.h"

#include "Engine/Engine.h"
#include "Kismet/KismetSystemLibrary.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Settings/SettingsBrightnessSubsystem.h"
#include "Settings/SettingsGameUserSettings.h"
#include "Settings/SettingsText.h"
#include "ViewModels/ActionSettingViewModel.h"
#include "ViewModels/OptionSettingViewModel.h"
#include "ViewModels/SliderSettingViewModel.h"
#include "ViewModels/ToggleSettingViewModel.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GraphicsSettingsViewModel)

namespace GraphicsSettings
{
	// Scalability levels 0-3. UGameUserSettings also has 4 (Cinematic), which is clamped to Epic here.
	constexpr int32 MaxQualityLevel = 3;

	TArray<FText> GetQualityLevelOptions()
	{
		return {
			SETTINGS_TEXT("QualityLow"),
			SETTINGS_TEXT("QualityMedium"),
			SETTINGS_TEXT("QualityHigh"),
			SETTINGS_TEXT("QualityEpic")
		};
	}

	int32 ToQualityIndex(int32 ScalabilityLevel)
	{
		return FMath::Clamp(ScalabilityLevel, 0, MaxQualityLevel);
	}

	// The engine's default resolution is 0 x 0, meaning none has been chosen, so the desktop's is used instead
	FIntPoint GetResolutionOrDesktop(const UGameUserSettings& UserSettings)
	{
		const FIntPoint Resolution = UserSettings.GetScreenResolution();
		return Resolution.GetMin() > 0 ? Resolution : UserSettings.GetDesktopResolution();
	}
}

void UGraphicsSettingsViewModel::Initialize()
{
	SetDisplayName(SETTINGS_TEXT("GraphicsTabDisplayName"));
	SetTabNameId("GraphicsSettings");

	// Window mode: option order matches EWindowMode (Fullscreen, WindowedFullscreen, Windowed).
	WindowMode = CreateSetting<UOptionSettingViewModel>(SETTINGS_TEXT("WindowMode"));
	WindowMode->Configure(
		{
			SETTINGS_TEXT("WindowModeFullscreen"),
			SETTINGS_TEXT("WindowModeWindowedFullscreen"),
			SETTINGS_TEXT("WindowModeWindowed")
		},
		static_cast<int32>(EWindowMode::Windowed));

	// Resolution: supported fullscreen resolutions, plus the current one and the desktop's if they aren't in the list.
	{
		// Asks the graphics driver for every display mode, so it gets its own scope in traces
		TRACE_CPUPROFILER_EVENT_SCOPE(GetSupportedFullscreenResolutions);
		UKismetSystemLibrary::GetSupportedFullscreenResolutions(ResolutionValues);
	}
	if (const UGameUserSettings* CurrentSettings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		ResolutionValues.AddUnique(GraphicsSettings::GetResolutionOrDesktop(*CurrentSettings));
		ResolutionValues.AddUnique(CurrentSettings->GetDesktopResolution());
	}
	ResolutionValues.Sort([](const FIntPoint& A, const FIntPoint& B)
	{
		return A.X != B.X ? A.X < B.X : A.Y < B.Y;
	});

	TArray<FText> ResolutionOptions;
	for (const FIntPoint& Value : ResolutionValues)
	{
		ResolutionOptions.Add(FText::Format(SETTINGS_TEXT("ResolutionFormat"),
			FText::AsNumber(Value.X, &FNumberFormattingOptions::DefaultNoGrouping()),
			FText::AsNumber(Value.Y, &FNumberFormattingOptions::DefaultNoGrouping())));
	}
	Resolution = CreateSetting<UOptionSettingViewModel>(SETTINGS_TEXT("Resolution"));
	Resolution->Configure(ResolutionOptions, INDEX_NONE);

	// Frame rate limit: 0 means unlimited.
	FrameRateLimitValues = { 30.0f, 60.0f, 120.0f, 144.0f, 0.0f };
	FrameRateLimit = CreateSetting<UOptionSettingViewModel>(SETTINGS_TEXT("FrameRateLimit"));
	FrameRateLimit->Configure(
		{
			SETTINGS_TEXT("FrameRate30"),
			SETTINGS_TEXT("FrameRate60"),
			SETTINGS_TEXT("FrameRate120"),
			SETTINGS_TEXT("FrameRate144"),
			SETTINGS_TEXT("FrameRateUnlimited")
		},
		FrameRateLimitValues.Num() - 1);

	VSync = CreateSetting<UToggleSettingViewModel>(SETTINGS_TEXT("VSync"));
	VSync->Configure(false);

	Brightness = CreateSetting<USliderSettingViewModel>(SETTINGS_TEXT("Brightness"));
	ConfigureBrightness(*Brightness);

	CalibrateBrightness = CreateSetting<UActionSettingViewModel>(SETTINGS_TEXT("BrightnessCalibration"));
	CalibrateBrightness->Configure(SETTINGS_TEXT("Calibrate"));

	// Quality: the preset first, then the individual settings it controls.
	const TArray<FText> QualityOptions = GraphicsSettings::GetQualityLevelOptions();
	QualityPreset = CreateSetting<UOptionSettingViewModel>(SETTINGS_TEXT("QualityPreset"));
	QualityPreset->Configure(QualityOptions, GraphicsSettings::MaxQualityLevel, SETTINGS_TEXT("QualityCustom"));

	ViewDistanceQuality = CreateSetting<UOptionSettingViewModel>(SETTINGS_TEXT("ViewDistanceQuality"));
	ShadowQuality = CreateSetting<UOptionSettingViewModel>(SETTINGS_TEXT("ShadowQuality"));
	TextureQuality = CreateSetting<UOptionSettingViewModel>(SETTINGS_TEXT("TextureQuality"));
	EffectsQuality = CreateSetting<UOptionSettingViewModel>(SETTINGS_TEXT("EffectsQuality"));
	for (UOptionSettingViewModel* QualitySetting : GetIndividualQualitySettings())
	{
		QualitySetting->Configure(QualityOptions, GraphicsSettings::MaxQualityLevel);
	}

	// Dependencies between settings.
	WindowMode->OnValueChanged.AddUObject(this, &ThisClass::HandleWindowModeChanged);
	QualityPreset->OnValueChanged.AddUObject(this, &ThisClass::HandleQualityPresetChanged);
	for (UOptionSettingViewModel* QualitySetting : GetIndividualQualitySettings())
	{
		QualitySetting->OnValueChanged.AddUObject(this, &ThisClass::HandleIndividualQualityChanged);
	}

	HandleWindowModeChanged(WindowMode);
}

void UGraphicsSettingsViewModel::ConfigureBrightness(USliderSettingViewModel& Setting)
{
	Setting.Configure(0.0f, 1.0f, 0.01f, USettingsBrightnessSubsystem::DefaultBrightness, ESliderValueFormat::Percent);
}

void UGraphicsSettingsViewModel::LoadFromSettings(const USettingsGameUserSettings& UserSettings)
{
	WindowMode->SetSelectedIndex(static_cast<int32>(UserSettings.GetFullscreenMode()));
	Resolution->SetSelectedIndex(ResolutionValues.IndexOfByKey(GraphicsSettings::GetResolutionOrDesktop(UserSettings)));
	FrameRateLimit->SetSelectedIndex(FindFrameRateLimitIndex(UserSettings.GetFrameRateLimit()));
	VSync->SetValue(UserSettings.IsVSyncEnabled());
	Brightness->SetValue(UserSettings.Brightness);

	// Set the individual qualities without the preset overwriting them, then derive the preset.
	TGuardValue<bool> Guard(bSyncingQuality, true);
	ViewDistanceQuality->SetSelectedIndex(GraphicsSettings::ToQualityIndex(UserSettings.GetViewDistanceQuality()));
	ShadowQuality->SetSelectedIndex(GraphicsSettings::ToQualityIndex(UserSettings.GetShadowQuality()));
	TextureQuality->SetSelectedIndex(GraphicsSettings::ToQualityIndex(UserSettings.GetTextureQuality()));
	EffectsQuality->SetSelectedIndex(GraphicsSettings::ToQualityIndex(UserSettings.GetVisualEffectQuality()));
	RefreshQualityPreset();
}

void UGraphicsSettingsViewModel::SaveToSettings(USettingsGameUserSettings& UserSettings) const
{
	UserSettings.SetFullscreenMode(EWindowMode::ConvertIntToWindowMode(WindowMode->GetSelectedIndex()));

	if (ResolutionValues.IsValidIndex(Resolution->GetSelectedIndex()))
	{
		UserSettings.SetScreenResolution(ResolutionValues[Resolution->GetSelectedIndex()]);
	}

	if (FrameRateLimitValues.IsValidIndex(FrameRateLimit->GetSelectedIndex()))
	{
		UserSettings.SetFrameRateLimit(FrameRateLimitValues[FrameRateLimit->GetSelectedIndex()]);
	}

	UserSettings.SetVSyncEnabled(VSync->GetValue());
	UserSettings.Brightness = Brightness->GetValue();

	UserSettings.SetViewDistanceQuality(ViewDistanceQuality->GetSelectedIndex());
	UserSettings.SetShadowQuality(ShadowQuality->GetSelectedIndex());
	UserSettings.SetTextureQuality(TextureQuality->GetSelectedIndex());
	UserSettings.SetVisualEffectQuality(EffectsQuality->GetSelectedIndex());
}

void UGraphicsSettingsViewModel::HandleWindowModeChanged(USettingViewModelBase* Setting)
{
	Resolution->SetIsEditable(WindowMode->GetSelectedIndex() != static_cast<int32>(EWindowMode::WindowedFullscreen));
}

void UGraphicsSettingsViewModel::HandleQualityPresetChanged(USettingViewModelBase* Setting)
{
	const int32 PresetIndex = QualityPreset->GetSelectedIndex();
	if (bSyncingQuality || PresetIndex == INDEX_NONE)
	{
		return;
	}

	TGuardValue<bool> Guard(bSyncingQuality, true);
	for (UOptionSettingViewModel* QualitySetting : GetIndividualQualitySettings())
	{
		QualitySetting->SetSelectedIndex(PresetIndex);
	}
}

void UGraphicsSettingsViewModel::HandleIndividualQualityChanged(USettingViewModelBase* Setting)
{
	if (bSyncingQuality)
	{
		return;
	}

	TGuardValue<bool> Guard(bSyncingQuality, true);
	RefreshQualityPreset();
}

void UGraphicsSettingsViewModel::RefreshQualityPreset()
{
	const TArray<UOptionSettingViewModel*, TInlineAllocator<4>> QualitySettings = GetIndividualQualitySettings();

	int32 SharedIndex = QualitySettings[0]->GetSelectedIndex();
	for (const UOptionSettingViewModel* QualitySetting : QualitySettings)
	{
		if (QualitySetting->GetSelectedIndex() != SharedIndex)
		{
			SharedIndex = INDEX_NONE;
			break;
		}
	}

	QualityPreset->SetSelectedIndex(SharedIndex);
}

int32 UGraphicsSettingsViewModel::FindFrameRateLimitIndex(float Limit) const
{
	const int32 UnlimitedIndex = FrameRateLimitValues.IndexOfByKey(0.0f);
	if (Limit <= 0.0f)
	{
		return UnlimitedIndex;
	}

	int32 ClosestIndex = UnlimitedIndex;
	float ClosestDistance = TNumericLimits<float>::Max();
	for (int32 Index = 0; Index < FrameRateLimitValues.Num(); ++Index)
	{
		const float Distance = FMath::Abs(FrameRateLimitValues[Index] - Limit);
		if (FrameRateLimitValues[Index] > 0.0f && Distance < ClosestDistance)
		{
			ClosestDistance = Distance;
			ClosestIndex = Index;
		}
	}
	return ClosestIndex;
}

TArray<UOptionSettingViewModel*, TInlineAllocator<4>> UGraphicsSettingsViewModel::GetIndividualQualitySettings() const
{
	return { ViewDistanceQuality, ShadowQuality, TextureQuality, EffectsQuality };
}

