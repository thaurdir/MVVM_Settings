// Fill out your copyright notice in the Description page of Project Settings.

#include "Settings/SettingsMenuSubsystem.h"

#include "CommonInputSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "ProfilingDebugging/MiscTrace.h"
#include "Settings/SettingsAudioSubsystem.h"
#include "Settings/SettingsBrightnessSubsystem.h"
#include "Settings/SettingsGameUserSettings.h"
#include "Settings/SettingsInputSubsystem.h"
#include "Settings/SettingsLanguageSubsystem.h"
#include "Settings/SettingsUISubsystem.h"
#include "ViewModels/AccessibilitySettingsViewModel.h"
#include "ViewModels/AudioSettingsViewModel.h"
#include "ViewModels/ControlsSettingsViewModel.h"
#include "ViewModels/GraphicsSettingsViewModel.h"
#include "ViewModels/KeyBindingSettingViewModel.h"
#include "ViewModels/KeyBindingsSettingsViewModel.h"
#include "ViewModels/OptionSettingViewModel.h"
#include "ViewModels/SettingsViewModel.h"
#include "ViewModels/SliderSettingViewModel.h"
#include "ViewModels/TextScaleViewModel.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingsMenuSubsystem)

USettingsMenuSubsystem* USettingsMenuSubsystem::Get(const ULocalPlayer* LocalPlayer)
{
	return LocalPlayer ? LocalPlayer->GetSubsystem<USettingsMenuSubsystem>() : nullptr;
}

USettingsViewModel* USettingsMenuSubsystem::GetSettingsViewModel()
{
	if (!SettingsViewModel)
	{
		CreateSettingsViewModel();
	}
	return SettingsViewModel;
}

void USettingsMenuSubsystem::CreateSettingsViewModel()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(USettingsMenuSubsystem::CreateSettingsViewModel);
	SettingsViewModel = NewObject<USettingsViewModel>(this);
	SettingsViewModel->Initialize();

	// Key bindings are saved by Enhanced Input instead of GameUserSettings.ini, so they're loaded separately
	if (const USettingsInputSubsystem* InputSubsystem = USettingsInputSubsystem::Get(GetLocalPlayer()))
	{
		InputSubsystem->LoadKeyBindings(*SettingsViewModel->GetKeyBindings());
	}

	// Instead of always previewing a changed setting, each setting has its own bLivePreview, which is on by default,
	// so we need to keep track of each setting's OnValueChanged delegate separately
	BindPreview(SettingsViewModel->GetAccessibility()->GetTextSize(), &ThisClass::HandleTextSizeChanged);
	BindPreview(SettingsViewModel->GetGraphics()->GetBrightness(), &ThisClass::HandleBrightnessChanged);

	const UAudioSettingsViewModel* Audio = SettingsViewModel->GetAudio();
	for (USliderSettingViewModel* Volume : { Audio->GetMasterVolume(), Audio->GetMusicVolume(), Audio->GetEffectsVolume(), Audio->GetDialogueVolume() })
	{
		BindPreview(Volume, &ThisClass::HandleVolumeChanged);
	}

	BindPreview(SettingsViewModel->GetControls()->GetButtonPrompts(), &ThisClass::HandleButtonPromptsChanged);
	BindPreview(SettingsViewModel->GetAccessibility()->GetLanguage(), &ThisClass::HandleLanguageChanged);

	SettingsViewModel->OnSettingsApplied.AddUObject(this, &ThisClass::HandleSettingsApplied);

	// Gamepad-only settings follow the active input method
	if (UCommonInputSubsystem* InputSubsystem = UCommonInputSubsystem::Get(GetLocalPlayer()))
	{
		InputSubsystem->OnInputMethodChangedNative.AddUObject(this, &ThisClass::HandleInputMethodChanged);
		HandleInputMethodChanged(InputSubsystem->GetCurrentInputType());
	}
}

void USettingsMenuSubsystem::BindPreview(USettingViewModelBase* Setting, FSettingHandler Handler)
{
	PreviewHandlers.Add(Setting, Handler);
	Setting->OnValueChanged.AddUObject(this, &ThisClass::HandlePreviewedSettingChanged);
}

void USettingsMenuSubsystem::HandlePreviewedSettingChanged(USettingViewModelBase* Setting)
{
	if (Setting->HasLivePreview())
	{
		(this->*PreviewHandlers.FindChecked(Setting))(Setting);
	}
}

void USettingsMenuSubsystem::HandleSettingsApplied(const TArray<USettingViewModelBase*>& ChangedSettings)
{
	// Mapped all at once instead of per changed binding, so Enhanced Input saves once
	const bool bKeyBindingsChanged = ChangedSettings.ContainsByPredicate([](const USettingViewModelBase* Setting)
	{
		return Setting->IsA<UKeyBindingSettingViewModel>();
	});
	const USettingsInputSubsystem* InputSubsystem = USettingsInputSubsystem::Get(GetLocalPlayer());
	if (bKeyBindingsChanged && InputSubsystem)
	{
		InputSubsystem->ApplyKeyBindings(*SettingsViewModel->GetKeyBindings());
	}

	for (USettingViewModelBase* Setting : ChangedSettings)
	{
		const FSettingHandler* Handler = PreviewHandlers.Find(Setting);
		if (Handler && !Setting->HasLivePreview())
		{
			(this->*(*Handler))(Setting);
		}
	}
}

void USettingsMenuSubsystem::HandleInputMethodChanged(ECommonInputType InputType)
{
	SettingsViewModel->GetControls()->SetUsingGamepad(InputType == ECommonInputType::Gamepad);
}

void USettingsMenuSubsystem::HandleButtonPromptsChanged(USettingViewModelBase* Setting)
{
	if (USettingsInputSubsystem* InputSubsystem = USettingsInputSubsystem::Get(GetLocalPlayer()))
	{
		const int32 SelectedIndex = CastChecked<UOptionSettingViewModel>(Setting)->GetSelectedIndex();
		InputSubsystem->SetButtonPrompts(static_cast<ESettingsButtonPrompts>(SelectedIndex));
	}
}

void USettingsMenuSubsystem::HandleLanguageChanged(USettingViewModelBase* Setting)
{
	const FString Culture = SettingsViewModel->GetAccessibility()->GetSelectedLanguage();
	USettingsLanguageSubsystem* LanguageSubsystem = USettingsLanguageSubsystem::Get(GetLocalPlayer());
	if (LanguageSubsystem && !Culture.IsEmpty())
	{
		LanguageSubsystem->SetLanguage(Culture);
	}
}

void USettingsMenuSubsystem::HandleBrightnessChanged(USettingViewModelBase* Setting)
{
	if (USettingsBrightnessSubsystem* BrightnessSubsystem = USettingsBrightnessSubsystem::Get(GetLocalPlayer()))
	{
		BrightnessSubsystem->SetBrightness(CastChecked<USliderSettingViewModel>(Setting)->GetValue());
	}
}

void USettingsMenuSubsystem::HandleVolumeChanged(USettingViewModelBase* Setting)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(USettingsMenuSubsystem::HandleVolumeChanged);
	if (USettingsAudioSubsystem* AudioSubsystem = USettingsAudioSubsystem::Get(GetLocalPlayer()))
	{
		AudioSubsystem->ApplyVolumes(SettingsViewModel->GetAudio()->GetVolumes());
	}
}

void USettingsMenuSubsystem::HandleTextSizeChanged(USettingViewModelBase* Setting)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(USettingsMenuSubsystem::HandleTextSizeChanged);
	TRACE_BOOKMARK(TEXT("Settings: text size changed"));
	const UGameInstance* GameInstance = GetLocalPlayer() ? GetLocalPlayer()->GetGameInstance() : nullptr;
	const USettingsUISubsystem* UISubsystem = GameInstance ? GameInstance->GetSubsystem<USettingsUISubsystem>() : nullptr;
	if (UTextScaleViewModel* TextScale = UISubsystem ? UISubsystem->GetTextScaleViewModel() : nullptr)
	{
		const int32 SelectedIndex = CastChecked<UOptionSettingViewModel>(Setting)->GetSelectedIndex();
		TextScale->SetTextSize(static_cast<ESettingsTextSize>(SelectedIndex));
	}
}
