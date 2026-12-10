// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "BrightnessCalibrationWidget.generated.h"


/**
 * Base class for the brightness calibration screen (WBP_BrightnessCalibration): a reference image and a Brightness slider.
 * 
 * It edits the shared Brightness setting from USettingsMenuSubsystem, which also previews it. Opened from the settings screen,
 * the change is applied or reverted with the rest. Opened on its own, like on the first launch, it applies when it closes.
 */
UCLASS(Abstract, Blueprintable)
class MVVM_SETTINGS_API UBrightnessCalibrationWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UBrightnessCalibrationWidget(const FObjectInitializer& ObjectInitializer);
	
	UFUNCTION(BlueprintPure, Category = "Brightness")
	static bool IsCalibrationNeeded();
	
	// Set to false when opened from the settings screen, so the change waits for its Apply. Resets to true each time the screen closes
	void SetApplyOnClose(bool bInApplyOnClose) { bApplyOnClose = bInApplyOnClose; }

protected:
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

private:
	bool bApplyOnClose = true;
};
