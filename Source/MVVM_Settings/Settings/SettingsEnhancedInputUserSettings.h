// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "SettingsEnhancedInputUserSettings.generated.h"

/**
 * Enhanced Input's player key settings, with each key mapping assigned to the keyboard or the gamepad.
 * 
 * The base class assigns every mapping to no device, so an action's keyboard and gamepad keys would share one list of slots
 * in the order the mapping context lists them. With a device each, both keys are in slot First of their own device.
 * Set as the User Settings Class in Project Settings → Engine → Enhanced Input
 */
UCLASS()
class MVVM_SETTINGS_API USettingsEnhancedInputUserSettings : public UEnhancedInputUserSettings
{
	GENERATED_BODY()

public:
	// The device a key binding is saved under: the default gamepad for gamepad keys, and the default keyboard and mouse for the rest
	static const FHardwareDeviceIdentifier& GetDeviceForKey(const FKey& Key);

protected:
	virtual FHardwareDeviceIdentifier DetermineHardwareDeviceForActionMapping(const FEnhancedActionKeyMapping& ActionMapping, const UInputMappingContext* IMC) const override;
};
