// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "SettingsInputSubsystem.generated.h"

class UCommonInputSubsystem;
class UEnhancedInputUserSettings;
class UKeyBindingsSettingsViewModel;
enum class ESettingsButtonPrompts : uint8;

// Connects the input settings to CommonUI and Enhanced Input for one local player.
UCLASS()
class MVVM_SETTINGS_API USettingsInputSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	static USettingsInputSubsystem* Get(const ULocalPlayer* LocalPlayer);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	void SetButtonPrompts(ESettingsButtonPrompts ButtonPrompts);

	// Fills the tab with the reserved keys and each binding's current and default keys
	void LoadKeyBindings(UKeyBindingsSettingsViewModel& KeyBindings) const;

	// Maps every binding's keys in Enhanced Input and saves them. Enhanced Input rebuilds its mappings on the next frame
	void ApplyKeyBindings(const UKeyBindingsSettingsViewModel& KeyBindings) const;

private:
	UEnhancedInputUserSettings* GetEnhancedInputUserSettings() const;

	void HandleGamepadChangeDetected(FName DetectedGamepadName);
	void ApplyGamepadName(FName GamepadName);

	UPROPERTY(Transient)
	TObjectPtr<UCommonInputSubsystem> CommonInputSubsystem;
	
	FName AutoGamepadName;
	
	FName ChosenGamepadName;
};
