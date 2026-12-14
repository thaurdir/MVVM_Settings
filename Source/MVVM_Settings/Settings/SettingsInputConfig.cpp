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

	ReservedKeys =
	{
		// Keyboard navigation, Accept, and Back
		EKeys::Up, EKeys::Down, EKeys::Left, EKeys::Right, EKeys::Tab,
		EKeys::Enter, EKeys::SpaceBar, EKeys::Escape,

		// Gamepad navigation, Accept, and Back
		EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right,
		EKeys::Gamepad_LeftStick_Up, EKeys::Gamepad_LeftStick_Down, EKeys::Gamepad_LeftStick_Left, EKeys::Gamepad_LeftStick_Right,
		EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right
	};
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
