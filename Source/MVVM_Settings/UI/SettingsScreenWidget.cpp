// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/SettingsScreenWidget.h"

#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "ProfilingDebugging/MiscTrace.h"
#include "UI/BrightnessCalibrationWidget.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "ViewModels/ActionSettingViewModel.h"
#include "ViewModels/GraphicsSettingsViewModel.h"
#include "ViewModels/SettingsViewModel.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingsScreenWidget)

DEFINE_LOG_CATEGORY_STATIC(LogSettingsScreen, Log, All);

void USettingsScreenWidget::TraceTabSelected(FName TabNameId) const
{
	TRACE_BOOKMARK(TEXT("Settings: tab %s"), *TabNameId.ToString());
}

void USettingsScreenWidget::NativeOnActivated()
{
	TRACE_BOOKMARK(TEXT("Settings: open"));
	Super::NativeOnActivated();
}

void USettingsScreenWidget::NativeOnInitialized()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(USettingsScreenWidget::NativeOnInitialized);
	// Runs once per widget instance, when the screen is first built. "Settings: open" comes later, after the stack's push transition
	TRACE_BOOKMARK(TEXT("Settings: build"));
	Super::NativeOnInitialized();
}

void USettingsScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();

	CalibrateBrightnessHandle = SettingsViewModel->GetGraphics()->GetCalibrateBrightness()->OnActivated.AddUObject(this, &ThisClass::HandleCalibrateBrightness);

	// Registered on construct like CommonUI's Back action, since the router drops a widget's bindings when it's destructed
	ResetActionHandle = RegisterActionBarAction(ResetAction, FSimpleDelegate::CreateUObject(SettingsViewModel.Get(), &USettingsViewModel::ResetToDefaults));
}

void USettingsScreenWidget::NativeDestruct()
{
	SettingsViewModel->GetGraphics()->GetCalibrateBrightness()->OnActivated.Remove(CalibrateBrightnessHandle);
	UnregisterActionBarAction(ResetActionHandle);

	Super::NativeDestruct();
}

void USettingsScreenWidget::HandleCalibrateBrightness(UActionSettingViewModel* Setting)
{
	if (!BrightnessCalibrationClass)
	{
		UE_LOG(LogSettingsScreen, Warning, TEXT("%s: no Brightness Calibration Class set, so the calibration screen can't open."), *GetName());
		return;
	}

	// Pushed over the settings screen like the discard dialog. It edits the same Brightness setting, so the change waits for Apply like the rest
	DialogStack->AddWidget<UBrightnessCalibrationWidget>(BrightnessCalibrationClass, [](UBrightnessCalibrationWidget& Widget)
	{
		Widget.SetApplyOnClose(false);
	});
}
