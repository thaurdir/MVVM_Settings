// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "InputCoreTypes.h"
#include "SettingsInputConfig.generated.h"

enum class ESettingsButtonPrompts : uint8;

// The menu's input settings.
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

	// Keys the Key Bindings tab won't bind, because the menu always needs them: navigation, Accept, and Back
	UPROPERTY(Config, EditAnywhere, Category = "Key Bindings")
	TArray<FKey> ReservedKeys;
};
