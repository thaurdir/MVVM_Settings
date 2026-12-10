// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/BrightnessCalibrationWidget.h"

#include "CommonInputModeTypes.h"
#include "MVVMSubsystem.h"
#include "Settings/SettingsMenuSubsystem.h"
#include "Settings/SettingsGameUserSettings.h"
#include "View/MVVMView.h"
#include "ViewModels/GraphicsSettingsViewModel.h"
#include "ViewModels/SettingsViewModel.h"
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

void UBrightnessCalibrationWidget::NativeOnActivated()
{
	USettingsMenuSubsystem* MenuSubsystem = USettingsMenuSubsystem::Get(GetOwningLocalPlayer());
	USliderSettingViewModel* Brightness = MenuSubsystem ? MenuSubsystem->GetSettingsViewModel()->GetGraphics()->GetBrightness() : nullptr;

	UMVVMView* View = UMVVMSubsystem::GetViewFromUserWidget(this);
	if (!Brightness || !View || !View->SetViewModelByClass(Brightness))
	{
		UE_LOG(LogBrightnessCalibration, Warning,
			TEXT("%s: couldn't set the Brightness viewmodel. Add a Slider Setting Viewmodel in the widget's Viewmodels panel with Creation Type 'Manual'."),
			*GetName());
	}

	Super::NativeOnActivated();
}

void UBrightnessCalibrationWidget::NativeOnDeactivated()
{
	// Applied on any close (Back, a Deactivate Widget call from a button), not only through the back handler
	if (bApplyOnClose)
	{
		USettingsGameUserSettings* UserSettings = USettingsGameUserSettings::Get();
		USettingsMenuSubsystem* MenuSubsystem = USettingsMenuSubsystem::Get(GetOwningLocalPlayer());
		if (UserSettings && MenuSubsystem)
		{
			// Saved along with the brightness by ApplyChanges
			UserSettings->bBrightnessCalibrated = true;
			MenuSubsystem->GetSettingsViewModel()->ApplyChanges();
		}
	}
	bApplyOnClose = true;

	Super::NativeOnDeactivated();
}

TOptional<FUIInputConfig> UBrightnessCalibrationWidget::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}
