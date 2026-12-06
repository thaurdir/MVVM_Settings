// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "SettingsInputConfig.generated.h"

enum class ESettingsButtonPrompts : uint8;

/**
 * The CommonUI gamepad names the Button Prompts option switches between. Each must match a controller data's Gamepad Name, and that controller data must be registered for the platform in Common Input Settings, or the prompts show no icons.
 * Set in Project Settings → Game → Settings Input, saved to DefaultGame.ini
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Settings Input"))
class MVVM_SETTINGS_API USettingsInputConfig : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	USettingsInputConfig();

	FName GetGamepadName(ESettingsButtonPrompts ButtonPrompts) const;

	UPROPERTY(Config, EditAnywhere, Category = "Button Prompts", meta = (GetOptions = "CommonInput.CommonInputBaseControllerData.GetRegisteredGamepads"))
	FName XboxGamepadName;

	UPROPERTY(Config, EditAnywhere, Category = "Button Prompts", meta = (GetOptions = "CommonInput.CommonInputBaseControllerData.GetRegisteredGamepads"))
	FName PlayStationGamepadName;

	UPROPERTY(Config, EditAnywhere, Category = "Button Prompts", meta = (GetOptions = "CommonInput.CommonInputBaseControllerData.GetRegisteredGamepads"))
	FName NintendoGamepadName;
};
