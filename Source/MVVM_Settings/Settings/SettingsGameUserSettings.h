// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "SettingsGameUserSettings.generated.h"

UENUM(BlueprintType)
enum class ESettingsTextSize : uint8
{
	Small,
	Default,
	Large,
	ExtraLarge
};

UENUM(BlueprintType)
enum class ESettingsColorblindMode : uint8
{
	Off,
	Deuteranopia,
	Protanopia,
	Tritanopia
};

// Which gamepad's button icons the prompts show. Auto leaves it to CommonUI's gamepad detection
UENUM(BlueprintType)
enum class ESettingsButtonPrompts : uint8
{
	Auto,
	Xbox,
	PlayStation,
	Nintendo
};

/**
 * The project's user settings, saved to GameUserSettings.ini. Graphics use the engine's own
 * fields; the other tabs' settings are added here as Config properties.
 *
 * Set as the engine's GameUserSettingsClassName in DefaultEngine.ini.
 */
UCLASS()
class MVVM_SETTINGS_API USettingsGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	USettingsGameUserSettings(const FObjectInitializer& ObjectInitializer);

	static USettingsGameUserSettings* Get();

	virtual void SetToDefaults() override;
	virtual void SaveSettings() override;

	// Audio
	UPROPERTY(Config, BlueprintReadOnly, Category = "Audio")
	float MasterVolume;

	UPROPERTY(Config, BlueprintReadOnly, Category = "Audio")
	float MusicVolume;

	UPROPERTY(Config, BlueprintReadOnly, Category = "Audio")
	float EffectsVolume;

	UPROPERTY(Config, BlueprintReadOnly, Category = "Audio")
	float DialogueVolume;
	
	// Graphics
	UPROPERTY(Config, BlueprintReadOnly, Category = "Graphics")
	float Brightness;
	
	UPROPERTY(Config, BlueprintReadOnly, Category = "Graphics")
	bool bBrightnessCalibrated;

	// Controls
	UPROPERTY(Config, BlueprintReadOnly, Category = "Controls")
	float LookSensitivity;

	UPROPERTY(Config, BlueprintReadOnly, Category = "Controls")
	bool bInvertY;

	UPROPERTY(Config, BlueprintReadOnly, Category = "Controls")
	bool bVibration;

	UPROPERTY(Config, BlueprintReadOnly, Category = "Controls")
	ESettingsButtonPrompts ButtonPrompts;

	// Accessibility
	UPROPERTY(Config, BlueprintReadOnly, Category = "Accessibility")
	FString Language;

	UPROPERTY(Config, BlueprintReadOnly, Category = "Accessibility")
	ESettingsTextSize TextSize;

	UPROPERTY(Config, BlueprintReadOnly, Category = "Accessibility")
	bool bSubtitles;

	UPROPERTY(Config, BlueprintReadOnly, Category = "Accessibility")
	bool bSubtitleBackground;

	UPROPERTY(Config, BlueprintReadOnly, Category = "Accessibility")
	ESettingsColorblindMode ColorblindMode;

private:
	void ResetProjectSettings();
};
