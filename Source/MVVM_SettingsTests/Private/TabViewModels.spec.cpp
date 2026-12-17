// Fill out your copyright notice in the Description page of Project Settings.

#include "Misc/AutomationTest.h"
#include "Settings/SettingsGameUserSettings.h"
#include "Settings/SettingsText.h"
#include "UObject/StrongObjectPtr.h"
#include "Settings/SettingsBrightnessSubsystem.h"
#include "Settings/SettingsLanguageSubsystem.h"
#include "ViewModels/AccessibilitySettingsViewModel.h"
#include "ViewModels/ActionSettingViewModel.h"
#include "ViewModels/AudioSettingsViewModel.h"
#include "ViewModels/ControlsSettingsViewModel.h"
#include "ViewModels/GraphicsSettingsViewModel.h"
#include "ViewModels/OptionSettingViewModel.h"
#include "ViewModels/SliderSettingViewModel.h"
#include "ViewModels/ToggleSettingViewModel.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SettingsTests
{
	// A settings object that isn't the engine's, so loading and saving never touch GameUserSettings.ini
	USettingsGameUserSettings* MakeDefaultSettings()
	{
		USettingsGameUserSettings* Settings = NewObject<USettingsGameUserSettings>(GetTransientPackage());
		Settings->SetToDefaults();
		return Settings;
	}
}

BEGIN_DEFINE_SPEC(FGraphicsSettingsViewModelSpec, "MVVM_Settings.Viewmodels.Tabs.Graphics", EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)
	TStrongObjectPtr<UGraphicsSettingsViewModel> Graphics;
	TArray<UOptionSettingViewModel*> GetIndividualQualities() const
	{
		return { Graphics->GetViewDistanceQuality(), Graphics->GetShadowQuality(), Graphics->GetTextureQuality(), Graphics->GetEffectsQuality() };
	}
END_DEFINE_SPEC(FGraphicsSettingsViewModelSpec)

void FGraphicsSettingsViewModelSpec::Define()
{
	BeforeEach([this]()
	{
		Graphics.Reset(NewObject<UGraphicsSettingsViewModel>());
		Graphics->Initialize();
	});

	AfterEach([this]()
	{
		Graphics.Reset();
	});

	Describe("Quality Preset", [this]()
	{
		It("sets all four quality settings", [this]()
		{
			Graphics->GetQualityPreset()->SetSelectedIndex(0);
			for (const UOptionSettingViewModel* Quality : GetIndividualQualities())
			{
				TestEqual(*Quality->GetDisplayName().ToString(), Quality->GetSelectedIndex(), 0);
			}
		});

		It("switches to Custom when one quality setting changes", [this]()
		{
			Graphics->GetQualityPreset()->SetSelectedIndex(3);
			Graphics->GetShadowQuality()->SetSelectedIndex(1);

			TestEqual(TEXT("Preset index"), Graphics->GetQualityPreset()->GetSelectedIndex(), static_cast<int32>(INDEX_NONE));
			TestEqual(TEXT("Preset text"), Graphics->GetQualityPreset()->GetSelectedOptionText().ToString(), SETTINGS_TEXT("QualityCustom").ToString());
			TestEqual(TEXT("Other qualities stay"), Graphics->GetTextureQuality()->GetSelectedIndex(), 3);
		});

		It("picks the matching preset when all four match again", [this]()
		{
			Graphics->GetQualityPreset()->SetSelectedIndex(3);
			for (UOptionSettingViewModel* Quality : GetIndividualQualities())
			{
				Quality->SetSelectedIndex(2);
			}
			TestEqual(TEXT("Preset index"), Graphics->GetQualityPreset()->GetSelectedIndex(), 2);
		});
	});

	It("loads and saves Brightness, which starts in the middle of its range", [this]()
	{
		TestEqual(TEXT("Default brightness"), Graphics->GetBrightness()->GetValue(), USettingsBrightnessSubsystem::DefaultBrightness);

		USettingsGameUserSettings* Source = SettingsTests::MakeDefaultSettings();
		Source->Brightness = 0.8f;
		Graphics->LoadFromSettings(*Source);

		USettingsGameUserSettings* Saved = SettingsTests::MakeDefaultSettings();
		Graphics->SaveToSettings(*Saved);
		TestEqual(TEXT("Saved brightness"), Saved->Brightness, 0.8f);
	});

	It("opens brightness calibration through its action row", [this]()
	{
		int32 Activations = 0;
		Graphics->GetCalibrateBrightness()->OnActivated.AddLambda([&Activations](UActionSettingViewModel*) { ++Activations; });
		Graphics->GetCalibrateBrightness()->Activate();

		TestEqual(TEXT("Activations"), Activations, 1);
		TestFalse(TEXT("Has unsaved changes after activating"), Graphics->IsDirty());
	});

	It("locks Resolution in Windowed Fullscreen", [this]()
	{
		Graphics->GetWindowMode()->SetSelectedIndex(static_cast<int32>(EWindowMode::WindowedFullscreen));
		TestFalse(TEXT("Windowed Fullscreen"), Graphics->GetResolution()->IsEditable());

		Graphics->GetWindowMode()->SetSelectedIndex(static_cast<int32>(EWindowMode::Windowed));
		TestTrue(TEXT("Windowed"), Graphics->GetResolution()->IsEditable());
	});

	It("resets Resolution to the desktop's", [this]()
	{
		const USettingsGameUserSettings* Defaults = SettingsTests::MakeDefaultSettings();
		TestEqual(TEXT("Engine default"), Defaults->GetScreenResolution(), FIntPoint::ZeroValue);
		Graphics->ResetToDefaults(*Defaults);

		USettingsGameUserSettings* Saved = SettingsTests::MakeDefaultSettings();
		Graphics->SaveToSettings(*Saved);
		TestNotEqual(TEXT("Selected index"), Graphics->GetResolution()->GetSelectedIndex(), static_cast<int32>(INDEX_NONE));
		TestEqual(TEXT("Saved resolution"), Saved->GetScreenResolution(), Defaults->GetDesktopResolution());
	});

	Describe("Loading and saving", [this]()
	{
		It("loads mixed qualities as a Custom preset", [this]()
		{
			USettingsGameUserSettings* Settings = SettingsTests::MakeDefaultSettings();
			Settings->SetViewDistanceQuality(1);
			Settings->SetShadowQuality(2);
			Settings->SetTextureQuality(3);
			Settings->SetVisualEffectQuality(0);
			Graphics->LoadFromSettings(*Settings);

			TestEqual(TEXT("View distance"), Graphics->GetViewDistanceQuality()->GetSelectedIndex(), 1);
			TestEqual(TEXT("Shadows"), Graphics->GetShadowQuality()->GetSelectedIndex(), 2);
			TestEqual(TEXT("Textures"), Graphics->GetTextureQuality()->GetSelectedIndex(), 3);
			TestEqual(TEXT("Effects"), Graphics->GetEffectsQuality()->GetSelectedIndex(), 0);
			TestEqual(TEXT("Preset"), Graphics->GetQualityPreset()->GetSelectedIndex(), static_cast<int32>(INDEX_NONE));
		});

		It("clamps Cinematic quality to Epic", [this]()
		{
			USettingsGameUserSettings* Settings = SettingsTests::MakeDefaultSettings();
			Settings->SetShadowQuality(4);
			Graphics->LoadFromSettings(*Settings);
			TestEqual(TEXT("Shadows"), Graphics->GetShadowQuality()->GetSelectedIndex(), 3);
		});

		It("snaps a frame rate limit to the closest option", [this]()
		{
			USettingsGameUserSettings* Settings = SettingsTests::MakeDefaultSettings();

			// Options: 30, 60, 120, 144, Unlimited
			Settings->SetFrameRateLimit(100.0f);
			Graphics->LoadFromSettings(*Settings);
			TestEqual(TEXT("100 snaps to 120"), Graphics->GetFrameRateLimit()->GetSelectedIndex(), 2);

			Settings->SetFrameRateLimit(0.0f);
			Graphics->LoadFromSettings(*Settings);
			TestEqual(TEXT("0 is Unlimited"), Graphics->GetFrameRateLimit()->GetSelectedIndex(), 4);
		});

		It("saves what it loaded", [this]()
		{
			USettingsGameUserSettings* Source = SettingsTests::MakeDefaultSettings();
			Source->SetFullscreenMode(EWindowMode::Windowed);
			Source->SetFrameRateLimit(60.0f);
			Source->SetVSyncEnabled(true);
			Source->SetViewDistanceQuality(1);
			Source->SetShadowQuality(2);
			Source->SetTextureQuality(0);
			Source->SetVisualEffectQuality(3);
			Graphics->LoadFromSettings(*Source);

			USettingsGameUserSettings* Saved = SettingsTests::MakeDefaultSettings();
			Graphics->SaveToSettings(*Saved);

			TestEqual(TEXT("Window mode"), static_cast<int32>(Saved->GetFullscreenMode()), static_cast<int32>(EWindowMode::Windowed));
			TestEqual(TEXT("Frame rate limit"), Saved->GetFrameRateLimit(), 60.0f);
			TestTrue(TEXT("VSync"), Saved->IsVSyncEnabled());
			TestEqual(TEXT("View distance"), Saved->GetViewDistanceQuality(), 1);
			TestEqual(TEXT("Shadows"), Saved->GetShadowQuality(), 2);
			TestEqual(TEXT("Textures"), Saved->GetTextureQuality(), 0);
			TestEqual(TEXT("Effects"), Saved->GetVisualEffectQuality(), 3);
		});
	});
}

BEGIN_DEFINE_SPEC(FAudioSettingsViewModelSpec, "MVVM_Settings.Viewmodels.Tabs.Audio", EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)
	TStrongObjectPtr<UAudioSettingsViewModel> Audio;
END_DEFINE_SPEC(FAudioSettingsViewModelSpec)

void FAudioSettingsViewModelSpec::Define()
{
	BeforeEach([this]()
	{
		Audio.Reset(NewObject<UAudioSettingsViewModel>());
		Audio->Initialize();
	});

	AfterEach([this]()
	{
		Audio.Reset();
	});

	It("loads and saves the four volumes", [this]()
	{
		USettingsGameUserSettings* Source = SettingsTests::MakeDefaultSettings();
		Source->MasterVolume = 0.8f;
		Source->MusicVolume = 0.6f;
		Source->EffectsVolume = 0.4f;
		Source->DialogueVolume = 0.2f;
		Audio->LoadFromSettings(*Source);

		USettingsGameUserSettings* Saved = SettingsTests::MakeDefaultSettings();
		Audio->SaveToSettings(*Saved);

		TestEqual(TEXT("Master"), Saved->MasterVolume, 0.8f);
		TestEqual(TEXT("Music"), Saved->MusicVolume, 0.6f);
		TestEqual(TEXT("Effects"), Saved->EffectsVolume, 0.4f);
		TestEqual(TEXT("Dialogue"), Saved->DialogueVolume, 0.2f);
	});

	It("clamps saved volumes outside 0 to 1", [this]()
	{
		USettingsGameUserSettings* Source = SettingsTests::MakeDefaultSettings();
		Source->MasterVolume = 1.5f;
		Source->MusicVolume = -0.5f;
		Audio->LoadFromSettings(*Source);

		TestEqual(TEXT("Master"), Audio->GetMasterVolume()->GetValue(), 1.0f);
		TestEqual(TEXT("Music"), Audio->GetMusicVolume()->GetValue(), 0.0f);
	});
}

BEGIN_DEFINE_SPEC(FControlsSettingsViewModelSpec, "MVVM_Settings.Viewmodels.Tabs.Controls", EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)
	TStrongObjectPtr<UControlsSettingsViewModel> Controls;
END_DEFINE_SPEC(FControlsSettingsViewModelSpec)

void FControlsSettingsViewModelSpec::Define()
{
	BeforeEach([this]()
	{
		Controls.Reset(NewObject<UControlsSettingsViewModel>());
		Controls->Initialize();
	});

	AfterEach([this]()
	{
		Controls.Reset();
	});

	It("only lets Vibration and Button Prompts be edited while a gamepad is in use", [this]()
	{
		Controls->SetUsingGamepad(false);
		TestFalse(TEXT("Vibration with mouse and keyboard"), Controls->GetVibration()->IsEditable());
		TestFalse(TEXT("Button Prompts with mouse and keyboard"), Controls->GetButtonPrompts()->IsEditable());

		Controls->SetUsingGamepad(true);
		TestTrue(TEXT("Vibration with a gamepad"), Controls->GetVibration()->IsEditable());
		TestTrue(TEXT("Button Prompts with a gamepad"), Controls->GetButtonPrompts()->IsEditable());
	});

	It("loads and saves its settings", [this]()
	{
		USettingsGameUserSettings* Source = SettingsTests::MakeDefaultSettings();
		Source->LookSensitivity = 2.5f;
		Source->bInvertY = true;
		Source->bVibration = false;
		Source->ButtonPrompts = ESettingsButtonPrompts::Nintendo;
		Controls->LoadFromSettings(*Source);

		USettingsGameUserSettings* Saved = SettingsTests::MakeDefaultSettings();
		Controls->SaveToSettings(*Saved);

		TestEqual(TEXT("Look sensitivity"), Saved->LookSensitivity, 2.5f);
		TestTrue(TEXT("Invert Y"), Saved->bInvertY);
		TestFalse(TEXT("Vibration"), Saved->bVibration);
		TestEqual(TEXT("Button prompts"), static_cast<int32>(Saved->ButtonPrompts), static_cast<int32>(ESettingsButtonPrompts::Nintendo));
	});

	It("lists the button prompt options in the same order as the setting", [this]()
	{
		USettingsGameUserSettings* Source = SettingsTests::MakeDefaultSettings();
		TestEqual(TEXT("Defaults to Auto"), static_cast<int32>(Source->ButtonPrompts), static_cast<int32>(ESettingsButtonPrompts::Auto));

		Source->ButtonPrompts = ESettingsButtonPrompts::PlayStation;
		Controls->LoadFromSettings(*Source);
		TestEqual(TEXT("PlayStation's option text"),
			Controls->GetButtonPrompts()->GetSelectedOptionText().ToString(),
			SETTINGS_TEXT("ButtonPromptsPlayStation").ToString());
	});
}

BEGIN_DEFINE_SPEC(FAccessibilitySettingsViewModelSpec, "MVVM_Settings.Viewmodels.Tabs.Accessibility", EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)
	TStrongObjectPtr<UAccessibilitySettingsViewModel> Accessibility;
END_DEFINE_SPEC(FAccessibilitySettingsViewModelSpec)

void FAccessibilitySettingsViewModelSpec::Define()
{
	BeforeEach([this]()
	{
		Accessibility.Reset(NewObject<UAccessibilitySettingsViewModel>());
		Accessibility->Initialize();
	});

	AfterEach([this]()
	{
		Accessibility.Reset();
	});

	It("only lets Subtitle Background be edited while Subtitles is on", [this]()
	{
		Accessibility->GetSubtitles()->SetValue(false);
		TestFalse(TEXT("Subtitles off"), Accessibility->GetSubtitleBackground()->IsEditable());

		Accessibility->GetSubtitles()->SetValue(true);
		TestTrue(TEXT("Subtitles on"), Accessibility->GetSubtitleBackground()->IsEditable());
	});

	It("loads and saves its settings", [this]()
	{
		USettingsGameUserSettings* Source = SettingsTests::MakeDefaultSettings();
		Source->TextSize = ESettingsTextSize::ExtraLarge;
		Source->bSubtitles = false;
		Source->bSubtitleBackground = false;
		Source->ColorblindMode = ESettingsColorblindMode::Tritanopia;
		Accessibility->LoadFromSettings(*Source);

		TestFalse(TEXT("Subtitle Background locked after loading"), Accessibility->GetSubtitleBackground()->IsEditable());

		USettingsGameUserSettings* Saved = SettingsTests::MakeDefaultSettings();
		Accessibility->SaveToSettings(*Saved);

		TestEqual(TEXT("Text size"), static_cast<int32>(Saved->TextSize), static_cast<int32>(ESettingsTextSize::ExtraLarge));
		TestFalse(TEXT("Subtitles"), Saved->bSubtitles);
		TestFalse(TEXT("Subtitle background"), Saved->bSubtitleBackground);
		TestEqual(TEXT("Colorblind mode"), static_cast<int32>(Saved->ColorblindMode), static_cast<int32>(ESettingsColorblindMode::Tritanopia));
	});

	It("changes the language only on Apply, and previews the other settings live", [this]()
	{
		TestFalse(TEXT("Language previews live"), Accessibility->GetLanguage()->HasLivePreview());
		TestTrue(TEXT("Text Size previews live"), Accessibility->GetTextSize()->HasLivePreview());
	});

	It("lists each language by its own name", [this]()
	{
		Accessibility->ConfigureLanguages({ TEXT("de"), TEXT("en") });

		const TArray<FText>& Options = Accessibility->GetLanguage()->GetOptions();
		TestEqual(TEXT("Number of languages"), Options.Num(), 2);
		TestEqual(TEXT("German's name"), Options[0].ToString(), FString(TEXT("Deutsch")));
		TestEqual(TEXT("English's name"), Options[1].ToString(), FString(TEXT("English")));
	});

	It("loads a regional language as its base language and saves the culture name", [this]()
	{
		Accessibility->ConfigureLanguages({ TEXT("de"), TEXT("en") });

		USettingsGameUserSettings* Source = SettingsTests::MakeDefaultSettings();
		Source->Language = TEXT("en-US");
		Accessibility->LoadFromSettings(*Source);
		TestEqual(TEXT("English's option index"), Accessibility->GetLanguage()->GetSelectedIndex(), 1);

		USettingsGameUserSettings* Saved = SettingsTests::MakeDefaultSettings();
		Accessibility->SaveToSettings(*Saved);
		TestEqual(TEXT("Saved language"), Saved->Language, FString(TEXT("en")));
	});

	It("falls back to the system language when the saved one isn't available", [this]()
	{
		const TArray<FString> Cultures = { TEXT("de"), TEXT("en") };
		Accessibility->ConfigureLanguages(Cultures);

		USettingsGameUserSettings* Source = SettingsTests::MakeDefaultSettings();
		Source->Language = TEXT("fr");
		Accessibility->LoadFromSettings(*Source);

		const int32 DefaultIndex = USettingsLanguageSubsystem::FindDefault(Cultures);
		TestTrue(TEXT("The default is one of the languages"), Cultures.IsValidIndex(DefaultIndex));
		TestEqual(TEXT("Selected language"), Accessibility->GetLanguage()->GetSelectedIndex(), DefaultIndex);
	});

	It("selects the matching option when loading a colorblind mode", [this]()
	{
		USettingsGameUserSettings* Source = SettingsTests::MakeDefaultSettings();
		Source->ColorblindMode = ESettingsColorblindMode::Protanopia;
		Accessibility->LoadFromSettings(*Source);

		TestEqual(TEXT("Protanopia's option index"), Accessibility->GetColorblindMode()->GetSelectedIndex(), 2);
		// Catches the options list falling out of order with the enum
		TestEqual(TEXT("Protanopia's option text"),
			Accessibility->GetColorblindMode()->GetSelectedOptionText().ToString(),
			SETTINGS_TEXT("ColorblindProtanopia").ToString());
	});
}

BEGIN_DEFINE_SPEC(FBrightnessSpec, "MVVM_Settings.Settings.Brightness", EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)
END_DEFINE_SPEC(FBrightnessSpec)

void FBrightnessSpec::Define()
{
	It("maps the default brightness to the engine's gamma and each end 0.5 away", [this]()
	{
		TestEqual(TEXT("Darkest"), USettingsBrightnessSubsystem::ToDisplayGamma(0.0f), 1.7f, KINDA_SMALL_NUMBER);
		TestEqual(TEXT("Default"), USettingsBrightnessSubsystem::ToDisplayGamma(USettingsBrightnessSubsystem::DefaultBrightness), 2.2f, KINDA_SMALL_NUMBER);
		TestEqual(TEXT("Brightest"), USettingsBrightnessSubsystem::ToDisplayGamma(1.0f), 2.7f, KINDA_SMALL_NUMBER);
		TestEqual(TEXT("Clamped above 1"), USettingsBrightnessSubsystem::ToDisplayGamma(2.0f), 2.7f, KINDA_SMALL_NUMBER);
	});
}

#endif
