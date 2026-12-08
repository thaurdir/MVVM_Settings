// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SettingsBrightnessSubsystem.generated.h"

/**
 * Applies the Brightness setting through the engine's display gamma, which both the 3D scene and the UI go through.
 * 
 * Applies the saved brightness when the game starts, and any brightness on request, which the settings screen and the
 * calibration screen use to preview the slider live.
 */
UCLASS()
class MVVM_SETTINGS_API USettingsBrightnessSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static USettingsBrightnessSubsystem* Get(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	void SetBrightness(float Brightness);

	// The Brightness setting's default, the middle of its 0-1 range
	static constexpr float DefaultBrightness = 0.5f;

	// The display gamma for a brightness. The default gives the engine's 2.2, and each end moves it by 0.5
	static float ToDisplayGamma(float Brightness);

private:
	// The gamma before PIE changed it, put back when PIE ends so the editor isn't left brighter or darker
	float OriginalDisplayGamma = 2.2f;
};
