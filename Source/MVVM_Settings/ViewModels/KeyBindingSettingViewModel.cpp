// Fill out your copyright notice in the Description page of Project Settings.

#include "ViewModels/KeyBindingSettingViewModel.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(KeyBindingSettingViewModel)

void UKeyBindingSettingViewModel::Configure(FName InMappingName)
{
	MappingName = InMappingName;
}

const FKey& UKeyBindingSettingViewModel::GetKey(EKeyBindingDevice Device) const
{
	return Device == EKeyBindingDevice::Gamepad ? GamepadKey : KeyboardKey;
}

const FKey& UKeyBindingSettingViewModel::GetDefaultKey(EKeyBindingDevice Device) const
{
	return Device == EKeyBindingDevice::Gamepad ? DefaultGamepadKey : DefaultKeyboardKey;
}

void UKeyBindingSettingViewModel::SetKey(EKeyBindingDevice Device, const FKey& NewKey)
{
	const bool bChanged = Device == EKeyBindingDevice::Gamepad
		? UE_MVVM_SET_PROPERTY_VALUE(GamepadKey, NewKey)
		: UE_MVVM_SET_PROPERTY_VALUE(KeyboardKey, NewKey);

	if (bChanged)
	{
		NotifyValueChanged();
	}
}

void UKeyBindingSettingViewModel::LoadKeys(const FKeyBindingKeys& Keys)
{
	DefaultKeyboardKey = Keys.DefaultKeyboard;
	DefaultGamepadKey = Keys.DefaultGamepad;

	// Baseline first, so the root viewmodel never sees the row as changed while it loads
	BaselineKeyboardKey = Keys.Keyboard;
	BaselineGamepadKey = Keys.Gamepad;
	SetKey(EKeyBindingDevice::Keyboard, Keys.Keyboard);
	SetKey(EKeyBindingDevice::Gamepad, Keys.Gamepad);
}

void UKeyBindingSettingViewModel::ResetToDefaults()
{
	SetKey(EKeyBindingDevice::Keyboard, DefaultKeyboardKey);
	SetKey(EKeyBindingDevice::Gamepad, DefaultGamepadKey);
}

void UKeyBindingSettingViewModel::RequestRebind(EKeyBindingDevice Device)
{
	if (IsEditable())
	{
		OnRebindRequested.Broadcast(this, Device);
	}
}

bool UKeyBindingSettingViewModel::IsDirty() const
{
	return KeyboardKey != BaselineKeyboardKey || GamepadKey != BaselineGamepadKey;
}

void UKeyBindingSettingViewModel::RevertToBaseline()
{
	SetKey(EKeyBindingDevice::Keyboard, BaselineKeyboardKey);
	SetKey(EKeyBindingDevice::Gamepad, BaselineGamepadKey);
}

void UKeyBindingSettingViewModel::CommitBaseline()
{
	BaselineKeyboardKey = KeyboardKey;
	BaselineGamepadKey = GamepadKey;
}
