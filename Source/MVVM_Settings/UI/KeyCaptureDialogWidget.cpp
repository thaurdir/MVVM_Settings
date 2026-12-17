// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/KeyCaptureDialogWidget.h"

#include "CommonButtonBase.h"
#include "CommonInputModeTypes.h"
#include "Settings/SettingsText.h"
#include "UI/SettingsTextBlock.h"
#include "ViewModels/KeyBindingsSettingsViewModel.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(KeyCaptureDialogWidget)

UKeyCaptureDialogWidget::UKeyCaptureDialogWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Blocks the settings screen's actions, so a key meant for the binding can't also press Apply or switch tabs
	bIsModal = true;

	// Takes focus itself, so every key press comes to NativeOnKeyDown
	SetIsFocusable(true);
}

void UKeyCaptureDialogWidget::Configure(UKeyBindingsSettingsViewModel* InKeyBindings, UKeyBindingSettingViewModel* InBinding, EKeyBindingDevice InDevice)
{
	KeyBindings = InKeyBindings;
	Binding = InBinding;
	Device = InDevice;
}

void UKeyCaptureDialogWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Never takes focus, so key presses still come to the dialog after a click on it
	CancelButton->SetIsFocusable(false);
	CancelButton->OnClicked().AddUObject(this, &ThisClass::Close);
}

void UKeyCaptureDialogWidget::NativeOnActivated()
{
	Super::NativeOnActivated();

	if (Binding)
	{
		const FText Prompt = Device == EKeyBindingDevice::Gamepad ? SETTINGS_TEXT("KeyCapturePromptGamepad") : SETTINGS_TEXT("KeyCapturePromptKeyboard");
		PromptText->SetText(FText::FormatNamed(Prompt, TEXT("Action"), Binding->GetDisplayName()));
	}
	MessageText->SetText(FText::GetEmpty());
}

void UKeyCaptureDialogWidget::NativeOnDeactivated()
{
	// Stacks reuse dialog instances, so don't keep the last binding
	KeyBindings = nullptr;
	Binding = nullptr;
	Super::NativeOnDeactivated();
}

UWidget* UKeyCaptureDialogWidget::NativeGetDesiredFocusTarget() const
{
	return const_cast<UKeyCaptureDialogWidget*>(this);
}

TOptional<FUIInputConfig> UKeyCaptureDialogWidget::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}

FReply UKeyCaptureDialogWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	// Handled even when ignored, so navigation and CommonUI's actions never see a key while the dialog is open
	const FKey Key = InKeyEvent.GetKey();
	if (InKeyEvent.IsRepeat() || !KeyBindings || !Binding)
	{
		return FReply::Handled();
	}

	if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right)
	{
		Close();
		return FReply::Handled();
	}

	switch (KeyBindings->TryAssignKey(Binding, Device, Key))
	{
		case EKeyBindingResult::Assigned:
		case EKeyBindingResult::Unchanged:
			Close();
			break;
		case EKeyBindingResult::Reserved:
			MessageText->SetText(FText::FormatNamed(SETTINGS_TEXT("KeyCaptureReserved"), TEXT("Key"), Key.GetDisplayName(false)));
			break;
		case EKeyBindingResult::WrongDevice:
			// Names the key, so pressing another wrong one still changes the message
			MessageText->SetText(FText::FormatNamed(
				Device == EKeyBindingDevice::Gamepad ? SETTINGS_TEXT("KeyCaptureWrongDeviceGamepad") : SETTINGS_TEXT("KeyCaptureWrongDeviceKeyboard"),
				TEXT("Key"), Key.GetDisplayName(false)));
			break;
	}
	return FReply::Handled();
}

void UKeyCaptureDialogWidget::Close()
{
	DeactivateWidget();
}
