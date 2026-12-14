// Fill out your copyright notice in the Description page of Project Settings.

#include "Settings/SettingsEnhancedInputUserSettings.h"

#include "EnhancedActionKeyMapping.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingsEnhancedInputUserSettings)

const FHardwareDeviceIdentifier& USettingsEnhancedInputUserSettings::GetDeviceForKey(const FKey& Key)
{
	return Key.IsGamepadKey() ? FHardwareDeviceIdentifier::DefaultGamepad : FHardwareDeviceIdentifier::DefaultKeyboardAndMouse;
}

FHardwareDeviceIdentifier USettingsEnhancedInputUserSettings::DetermineHardwareDeviceForActionMapping(const FEnhancedActionKeyMapping& ActionMapping, const UInputMappingContext* IMC) const
{
	return GetDeviceForKey(ActionMapping.Key);
}
