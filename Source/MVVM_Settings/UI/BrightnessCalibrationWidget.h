// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "BrightnessCalibrationWidget.generated.h"

class USettingViewModelBase;
class USliderSettingViewModel;

/**
 * Base class for the brightness calibration screen (WBP_BrightnessCalibration): a reference image and a Brightness slider.
 * 
 * Opened from the settings screen, it edits the settings screen's own Brightness setting, so the change is applied or reverted
 * with the rest. Opened on its own, like on the first launch, it edits the saved brightness and saves it when closed.
 */
UCLASS(Abstract, Blueprintable)
class MVVM_SETTINGS_API UBrightnessCalibrationWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UBrightnessCalibrationWidget(const FObjectInitializer& ObjectInitializer);
	
	UFUNCTION(BlueprintPure, Category = "Brightness")
	static bool IsCalibrationNeeded();
	
	void SetBrightnessSetting(USliderSettingViewModel* Setting);

protected:
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

private:
	void HandleBrightnessChanged(USettingViewModelBase* Setting);

	UPROPERTY(Transient)
	TObjectPtr<USliderSettingViewModel> BrightnessSetting;

	// True when the screen made its own setting from the saved brightness, so it previews and saves it itself
	bool bOwnsSetting = false;
};
