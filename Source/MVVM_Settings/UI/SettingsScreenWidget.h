// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/SettingsScreenBase.h"
#include "SettingsScreenWidget.generated.h"

class UActionSettingViewModel;
class UBrightnessCalibrationWidget;
class UKeyBindingSettingViewModel;
class UKeyCaptureDialogWidget;
enum class EKeyBindingDevice : uint8;

// Base class for the full settings screen (WBP_SettingsScreen)
UCLASS(Abstract, Blueprintable)
class MVVM_SETTINGS_API USettingsScreenWidget : public USettingsScreenBase
{
	GENERATED_BODY()

public:
	// Marks a tab switch in Unreal Insights traces. Call from the tab list's On Tab Selected
	UFUNCTION(BlueprintCallable, Category = "Settings|Profiling")
	void TraceTabSelected(FName TabNameId) const;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeOnActivated() override;

	UPROPERTY(EditDefaultsOnly, Category = "Settings")
	TSubclassOf<UBrightnessCalibrationWidget> BrightnessCalibrationClass;

	// Opened on the dialog stack when a key binding asks for a new key
	UPROPERTY(EditDefaultsOnly, Category = "Settings")
	TSubclassOf<UKeyCaptureDialogWidget> KeyCaptureDialogClass;

	// Always shown in the action bar. Only on the full screen, since it resets every setting, including ones quick settings doesn't show
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Actions")
	TObjectPtr<UInputAction> ResetAction;

private:
	void HandleCalibrateBrightness(UActionSettingViewModel* Setting);
	void HandleKeyRebindRequested(UKeyBindingSettingViewModel* Binding, EKeyBindingDevice Device);

	FUIActionBindingHandle ResetActionHandle;
	FDelegateHandle CalibrateBrightnessHandle;
	FDelegateHandle KeyRebindRequestedHandle;
};
