// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "ViewModels/KeyBindingSettingViewModel.h"
#include "KeyCaptureDialogWidget.generated.h"

class UCommonButtonBase;
class UKeyBindingsSettingsViewModel;
class USettingsTextBlock;

// Modal dialog that waits for the next key press and gives it to one key binding.
UCLASS(Abstract, Blueprintable)
class MVVM_SETTINGS_API UKeyCaptureDialogWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UKeyCaptureDialogWidget(const FObjectInitializer& ObjectInitializer);

	// Call before the dialog activates. Binding's Device key is replaced with the next key pressed
	void Configure(UKeyBindingsSettingsViewModel* InKeyBindings, UKeyBindingSettingViewModel* InBinding, EKeyBindingDevice InDevice);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	
	UPROPERTY(BlueprintReadOnly, Category = "Key Capture", meta = (BindWidget))
	TObjectPtr<USettingsTextBlock> PromptText;
	
	UPROPERTY(BlueprintReadOnly, Category = "Key Capture", meta = (BindWidget))
	TObjectPtr<USettingsTextBlock> MessageText;

	// For the mouse. Escape and the gamepad's Back button cancel too, through NativeOnKeyDown
	UPROPERTY(BlueprintReadOnly, Category = "Key Capture", meta = (BindWidget))
	TObjectPtr<UCommonButtonBase> CancelButton;

private:
	void Close();

	UPROPERTY(Transient)
	TObjectPtr<UKeyBindingsSettingsViewModel> KeyBindings;

	UPROPERTY(Transient)
	TObjectPtr<UKeyBindingSettingViewModel> Binding;

	EKeyBindingDevice Device = EKeyBindingDevice::Keyboard;
};
