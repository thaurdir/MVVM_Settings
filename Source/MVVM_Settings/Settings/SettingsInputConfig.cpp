// Fill out your copyright notice in the Description page of Project Settings.

#include "Settings/SettingsInputConfig.h"

#include "Settings/SettingsGameUserSettings.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingsInputConfig)

USettingsInputConfig::USettingsInputConfig()
	: XboxGamepadName("XSX")
	, PlayStationGamepadName("PS5")
	, NintendoGamepadName("Switch2")
{
	CategoryName = TEXT("Game");
}

FName USettingsInputConfig::GetGamepadName(ESettingsButtonPrompts ButtonPrompts) const
{
	switch (ButtonPrompts)
	{
		case ESettingsButtonPrompts::Xbox:
			return XboxGamepadName;
		case ESettingsButtonPrompts::PlayStation:
			return PlayStationGamepadName;
		case ESettingsButtonPrompts::Nintendo:
			return NintendoGamepadName;
		default:
			return NAME_None;
	}
}
