// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "CommonInputTypeEnum.h"
#include "ViewModels/KeyBindingSettingViewModel.h"
#include "KeyCaptureDialogWidget.generated.h"

class UImage;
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
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	
	UPROPERTY(BlueprintReadOnly, Category = "Key Capture", meta = (BindWidget))
	TObjectPtr<USettingsTextBlock> PromptText;
	
	UPROPERTY(BlueprintReadOnly, Category = "Key Capture", meta = (BindWidget))
	TObjectPtr<USettingsTextBlock> MessageText;

	// The cancel key's icon: Escape, or the gamepad's Back button, whichever the player is using
	UPROPERTY(BlueprintReadOnly, Category = "Key Capture", meta = (BindWidget))
	TObjectPtr<UImage> CancelKeyIcon;

	// "Cancel" beside the icon, or "Press Esc to cancel" when the key has no icon
	UPROPERTY(BlueprintReadOnly, Category = "Key Capture", meta = (BindWidget))
	TObjectPtr<USettingsTextBlock> CancelText;

private:
	void Close();
	void HandleInputMethodChanged(ECommonInputType InputType);
	void RefreshCancelHint();

	UPROPERTY(Transient)
	TObjectPtr<UKeyBindingsSettingsViewModel> KeyBindings;

	UPROPERTY(Transient)
	TObjectPtr<UKeyBindingSettingViewModel> Binding;

	EKeyBindingDevice Device = EKeyBindingDevice::Keyboard;
	FDelegateHandle InputMethodChangedHandle;
};
