// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/BrightnessCalibrationWidget.h"

#include "CommonInputModeTypes.h"
#include "MVVMSubsystem.h"
#include "Settings/SettingsBrightnessSubsystem.h"
#include "Settings/SettingsGameUserSettings.h"
#include "View/MVVMView.h"
#include "ViewModels/GraphicsSettingsViewModel.h"
#include "ViewModels/SliderSettingViewModel.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BrightnessCalibrationWidget)

DEFINE_LOG_CATEGORY_STATIC(LogBrightnessCalibration, Log, All);

namespace BrightnessCalibration
{
	// The flag lives on the engine's settings object, which the editor keeps between PIE sessions, so editing the ini doesn't bring the screen back
	FAutoConsoleCommand ResetCommand(
		TEXT("Settings.ResetBrightnessCalibration"),
		TEXT("Shows the brightness calibration screen again on the next launch, or the next PIE session"),
		FConsoleCommandDelegate::CreateLambda([]()
		{
			if (USettingsGameUserSettings* UserSettings = USettingsGameUserSettings::Get())
			{
				UserSettings->bBrightnessCalibrated = false;
				UserSettings->SaveSettings();
			}
		}));
}

UBrightnessCalibrationWidget::UBrightnessCalibrationWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Back (Escape / B) closes the screen
	bIsBackHandler = true;

	// Blocks the screens underneath, so their actions (like the settings screen's Apply) can't fire or show in the action bar
	bIsModal = true;
}

bool UBrightnessCalibrationWidget::IsCalibrationNeeded()
{
	const USettingsGameUserSettings* UserSettings = USettingsGameUserSettings::Get();
	return UserSettings && !UserSettings->bBrightnessCalibrated;
}

void UBrightnessCalibrationWidget::SetBrightnessSetting(USliderSettingViewModel* Setting)
{
	BrightnessSetting = Setting;
	bOwnsSetting = false;
}

void UBrightnessCalibrationWidget::NativeOnActivated()
{
	if (!BrightnessSetting)
	{
		BrightnessSetting = NewObject<USliderSettingViewModel>(this);
		UGraphicsSettingsViewModel::ConfigureBrightness(*BrightnessSetting);
		if (const USettingsGameUserSettings* UserSettings = USettingsGameUserSettings::Get())
		{
			BrightnessSetting->SetValue(UserSettings->Brightness);
			BrightnessSetting->CommitBaseline();
		}

		// Nothing else previews this setting, so the screen does
		BrightnessSetting->OnValueChanged.AddUObject(this, &ThisClass::HandleBrightnessChanged);
		bOwnsSetting = true;
	}
	
	UMVVMView* View = UMVVMSubsystem::GetViewFromUserWidget(this);
	if (!View || !View->SetViewModelByClass(BrightnessSetting))
	{
		UE_LOG(LogBrightnessCalibration, Warning,
			TEXT("%s: couldn't set the Brightness viewmodel. Add a Slider Setting Viewmodel in the widget's Viewmodels panel with Creation Type 'Manual'."),
			*GetName());
	}

	Super::NativeOnActivated();
}

void UBrightnessCalibrationWidget::NativeOnDeactivated()
{
	// Saved on any close (Back, a Deactivate Widget call from a button), not only through the back handler
	if (bOwnsSetting)
	{
		if (USettingsGameUserSettings* UserSettings = USettingsGameUserSettings::Get())
		{
			UserSettings->Brightness = BrightnessSetting->GetValue();
			UserSettings->bBrightnessCalibrated = true;
			UserSettings->SaveSettings();
		}
	}

	Super::NativeOnDeactivated();
}

TOptional<FUIInputConfig> UBrightnessCalibrationWidget::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}

void UBrightnessCalibrationWidget::HandleBrightnessChanged(USettingViewModelBase* Setting)
{
	if (USettingsBrightnessSubsystem* BrightnessSubsystem = USettingsBrightnessSubsystem::Get(this))
	{
		BrightnessSubsystem->SetBrightness(BrightnessSetting->GetValue());
	}
}
