// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/SettingsScreenWidget.h"

#include "CommonInputModeTypes.h"
#include "CommonInputSubsystem.h"
#include "Input/CommonUIInputTypes.h"
#include "Input/UIActionBindingHandle.h"
#include "MVVMSubsystem.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "ProfilingDebugging/MiscTrace.h"
#include "Settings/SettingsAudioSubsystem.h"
#include "Settings/SettingsBrightnessSubsystem.h"
#include "Settings/SettingsGameUserSettings.h"
#include "Settings/SettingsInputSubsystem.h"
#include "Settings/SettingsLanguageSubsystem.h"
#include "Settings/SettingsUISubsystem.h"
#include "UI/BrightnessCalibrationWidget.h"
#include "UI/ConfirmationDialogWidget.h"
#include "View/MVVMView.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "ViewModels/AccessibilitySettingsViewModel.h"
#include "ViewModels/ActionSettingViewModel.h"
#include "ViewModels/AudioSettingsViewModel.h"
#include "ViewModels/ControlsSettingsViewModel.h"
#include "ViewModels/GraphicsSettingsViewModel.h"
#include "ViewModels/OptionSettingViewModel.h"
#include "ViewModels/SettingsViewModel.h"
#include "ViewModels/SliderSettingViewModel.h"
#include "ViewModels/TextScaleViewModel.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingsScreenWidget)

DEFINE_LOG_CATEGORY_STATIC(LogSettingsScreen, Log, All);

USettingsScreenWidget::USettingsScreenWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Back (Escape / B) closes the screen
	bIsBackHandler = true;
}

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

	SettingsViewModel = NewObject<USettingsViewModel>(this);
	SettingsViewModel->Initialize();

	// Hand the viewmodel to the MVVM view. This fills the Blueprint's "Manual" viewmodel slot of the matching class
	UMVVMView* View = UMVVMSubsystem::GetViewFromUserWidget(this);
	if (!View || !View->SetViewModelByClass(SettingsViewModel))
	{
		UE_LOG(LogSettingsScreen, Warning,
			TEXT("%s: couldn't set the Settings Viewmodel. Add one in the widget's Viewmodels panel with Creation Type 'Manual'."),
			*GetName());
	}

	// Instead of always previewing a changed setting, each setting has its own bLivePreview, which is on by default,
	// so we need to keep track of each setting's OnValueChanged delegate separately 
	BindPreview(SettingsViewModel->GetAccessibility()->GetTextSize(), &ThisClass::HandleTextSizeChanged);

	// The calibration screen edits this same setting, so its changes preview through here too
	BindPreview(SettingsViewModel->GetGraphics()->GetBrightness(), &ThisClass::HandleBrightnessChanged);
	SettingsViewModel->GetGraphics()->GetCalibrateBrightness()->OnActivated.AddUObject(this, &ThisClass::HandleCalibrateBrightness);
	
	const UAudioSettingsViewModel* Audio = SettingsViewModel->GetAudio();
	for (USliderSettingViewModel* Volume : { Audio->GetMasterVolume(), Audio->GetMusicVolume(), Audio->GetEffectsVolume(), Audio->GetDialogueVolume() })
	{
		BindPreview(Volume, &ThisClass::HandleVolumeChanged);
	}
	
	BindPreview(SettingsViewModel->GetControls()->GetButtonPrompts(), &ThisClass::HandleButtonPromptsChanged);
	BindPreview(SettingsViewModel->GetAccessibility()->GetLanguage(), &ThisClass::HandleLanguageChanged);

	SettingsViewModel->OnSettingsApplied.AddUObject(this, &ThisClass::HandleSettingsApplied);

	// The same FieldNotify a widget binding listens to, watched from C++ to add and remove the Apply and Revert actions
	SettingsViewModel->AddFieldValueChangedDelegate(USettingsViewModel::FFieldNotificationClassDescriptor::bHasUnsavedChanges,
		INotifyFieldValueChanged::FFieldValueChangedDelegate::CreateUObject(this, &ThisClass::HandleUnsavedChangesChanged));

	// Gamepad-only settings follow the active input method
	if (UCommonInputSubsystem* InputSubsystem = UCommonInputSubsystem::Get(GetOwningLocalPlayer()))
	{
		InputSubsystem->OnInputMethodChangedNative.AddUObject(this, &ThisClass::HandleInputMethodChanged);
		HandleInputMethodChanged(InputSubsystem->GetCurrentInputType());
	}
}

void USettingsScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();
	bConstructed = true;

	// Registered on construct like CommonUI's Back action, since the router drops a widget's bindings when it's destructed
	ResetActionHandle = RegisterSettingsAction(ResetAction, &USettingsViewModel::ResetToDefaults);
	UpdateUnsavedChangesActions();
}

void USettingsScreenWidget::NativeDestruct()
{
	bConstructed = false;
	UnregisterSettingsAction(ApplyActionHandle);
	UnregisterSettingsAction(RevertActionHandle);
	UnregisterSettingsAction(ResetActionHandle);

	Super::NativeDestruct();
}

FUIActionBindingHandle USettingsScreenWidget::RegisterSettingsAction(const FDataTableRowHandle& Action, void (USettingsViewModel::*Function)())
{
	if (Action.IsNull())
	{
		UE_LOG(LogSettingsScreen, Warning, TEXT("%s: an action row isn't set under Settings|Actions, so it won't show in the action bar."), *GetName());
		return FUIActionBindingHandle();
	}

	FBindUIActionArgs BindArgs(Action, /*bShouldDisplayInActionBar*/ true, FSimpleDelegate::CreateUObject(SettingsViewModel.Get(), Function));
	return RegisterUIActionBinding(BindArgs);
}

void USettingsScreenWidget::UnregisterSettingsAction(FUIActionBindingHandle& Handle)
{
	if (Handle.IsValid())
	{
		// RemoveActionBinding only takes it off the screen. Unregister deletes it, or registering the same action again fails as a duplicate
		RemoveActionBinding(Handle);
		Handle.Unregister();
	}
}

void USettingsScreenWidget::UpdateUnsavedChangesActions()
{
	// Bindings only exist while the screen is constructed
	if (!bConstructed)
	{
		return;
	}

	const bool bShow = SettingsViewModel->HasUnsavedChanges();
	if (bShow && !ApplyActionHandle.IsValid())
	{
		ApplyActionHandle = RegisterSettingsAction(ApplyAction, &USettingsViewModel::ApplyChanges);
		RevertActionHandle = RegisterSettingsAction(RevertAction, &USettingsViewModel::RevertChanges);
	}
	else if (!bShow)
	{
		UnregisterSettingsAction(ApplyActionHandle);
		UnregisterSettingsAction(RevertActionHandle);
	}
}

void USettingsScreenWidget::HandleUnsavedChangesChanged(UObject* ViewModel, UE::FieldNotification::FFieldId FieldId)
{
	UpdateUnsavedChangesActions();
}

TOptional<FUIInputConfig> USettingsScreenWidget::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}

bool USettingsScreenWidget::NativeOnHandleBackAction()
{
	if (SettingsViewModel && SettingsViewModel->HasUnsavedChanges())
	{
		if (DiscardChangesDialogClass)
		{
			if (UConfirmationDialogWidget* Dialog = DialogStack->AddWidget<UConfirmationDialogWidget>(DiscardChangesDialogClass))
			{
				Dialog->OnResult.AddUObject(this, &ThisClass::HandleDiscardChangesResult);
				return true;
			}
		}

		UE_LOG(LogSettingsScreen, Warning, TEXT("%s: no Discard Changes Dialog Class set. Discarding changes without asking."), *GetName());
		SettingsViewModel->RevertChanges();
	}

	return Super::NativeOnHandleBackAction();
}

void USettingsScreenWidget::BindPreview(USettingViewModelBase* Setting, FSettingHandler Handler)
{
	PreviewHandlers.Add(Setting, Handler);
	Setting->OnValueChanged.AddUObject(this, &ThisClass::HandlePreviewedSettingChanged);
}

void USettingsScreenWidget::HandlePreviewedSettingChanged(USettingViewModelBase* Setting)
{
	if (Setting->HasLivePreview())
	{
		(this->*PreviewHandlers.FindChecked(Setting))(Setting);
	}
}

void USettingsScreenWidget::HandleSettingsApplied(const TArray<USettingViewModelBase*>& ChangedSettings)
{
	for (USettingViewModelBase* Setting : ChangedSettings)
	{
		const FSettingHandler* Handler = PreviewHandlers.Find(Setting);
		if (Handler && !Setting->HasLivePreview())
		{
			(this->*(*Handler))(Setting);
		}
	}
}

void USettingsScreenWidget::HandleDiscardChangesResult(bool bConfirmed)
{
	if (bConfirmed)
	{
		SettingsViewModel->RevertChanges();
		DeactivateWidget();
	}
}

void USettingsScreenWidget::HandleInputMethodChanged(ECommonInputType InputType)
{
	SettingsViewModel->GetControls()->SetUsingGamepad(InputType == ECommonInputType::Gamepad);
}

void USettingsScreenWidget::HandleButtonPromptsChanged(USettingViewModelBase* Setting)
{
	if (USettingsInputSubsystem* InputSubsystem = USettingsInputSubsystem::Get(GetOwningLocalPlayer()))
	{
		const int32 SelectedIndex = CastChecked<UOptionSettingViewModel>(Setting)->GetSelectedIndex();
		InputSubsystem->SetButtonPrompts(static_cast<ESettingsButtonPrompts>(SelectedIndex));
	}
}

void USettingsScreenWidget::HandleLanguageChanged(USettingViewModelBase* Setting)
{
	const FString Culture = SettingsViewModel->GetAccessibility()->GetSelectedLanguage();
	USettingsLanguageSubsystem* LanguageSubsystem = USettingsLanguageSubsystem::Get(this);
	if (LanguageSubsystem && !Culture.IsEmpty())
	{
		LanguageSubsystem->SetLanguage(Culture);
	}
}

void USettingsScreenWidget::HandleBrightnessChanged(USettingViewModelBase* Setting)
{
	if (USettingsBrightnessSubsystem* BrightnessSubsystem = USettingsBrightnessSubsystem::Get(this))
	{
		BrightnessSubsystem->SetBrightness(CastChecked<USliderSettingViewModel>(Setting)->GetValue());
	}
}

void USettingsScreenWidget::HandleCalibrateBrightness(UActionSettingViewModel* Setting)
{
	if (!BrightnessCalibrationClass)
	{
		UE_LOG(LogSettingsScreen, Warning, TEXT("%s: no Brightness Calibration Class set, so the calibration screen can't open."), *GetName());
		return;
	}

	// Pushed over the settings screen like the discard dialog, editing the screen's own Brightness setting
	USliderSettingViewModel* Brightness = SettingsViewModel->GetGraphics()->GetBrightness();
	DialogStack->AddWidget<UBrightnessCalibrationWidget>(BrightnessCalibrationClass, [Brightness](UBrightnessCalibrationWidget& Widget)
	{
		Widget.SetBrightnessSetting(Brightness);
	});
}

void USettingsScreenWidget::HandleVolumeChanged(USettingViewModelBase* Setting)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(USettingsScreenWidget::HandleVolumeChanged);
	if (USettingsAudioSubsystem* AudioSubsystem = USettingsAudioSubsystem::Get(this))
	{
		AudioSubsystem->ApplyVolumes(SettingsViewModel->GetAudio()->GetVolumes());
	}
}

void USettingsScreenWidget::HandleTextSizeChanged(USettingViewModelBase* Setting)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(USettingsScreenWidget::HandleTextSizeChanged);
	TRACE_BOOKMARK(TEXT("Settings: text size changed"));
	const UGameInstance* GameInstance = GetGameInstance();
	const USettingsUISubsystem* UISubsystem = GameInstance ? GameInstance->GetSubsystem<USettingsUISubsystem>() : nullptr;
	if (UTextScaleViewModel* TextScale = UISubsystem ? UISubsystem->GetTextScaleViewModel() : nullptr)
	{
		const int32 SelectedIndex = CastChecked<UOptionSettingViewModel>(Setting)->GetSelectedIndex();
		TextScale->SetTextSize(static_cast<ESettingsTextSize>(SelectedIndex));
	}
}
