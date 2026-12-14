// Fill out your copyright notice in the Description page of Project Settings.

#include "ViewModels/KeyBindingsSettingsViewModel.h"

#include "Settings/SettingsText.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(KeyBindingsSettingsViewModel)

void UKeyBindingsSettingsViewModel::Initialize()
{
	SetDisplayName(SETTINGS_TEXT("KeyBindingsTabDisplayName"));
	SetTabNameId("KeyBindingsSettings");

	// Names match each Input Action's Player Mappable Key Settings. All Settings on quick settings uses the Open Settings action, so it moves with it
	OpenSettings = CreateBinding(SETTINGS_TEXT("OpenSettings"), "UI_OpenSettings");
	QuickSettings = CreateBinding(SETTINGS_TEXT("QuickSettings"), "UI_QuickSettings");
	Apply = CreateBinding(SETTINGS_TEXT("Apply"), "UI_Apply");
	Revert = CreateBinding(SETTINGS_TEXT("Revert"), "UI_Revert");
	Reset = CreateBinding(SETTINGS_TEXT("ResetToDefaults"), "UI_Reset");
	PreviousTab = CreateBinding(SETTINGS_TEXT("PreviousTab"), "UI_PreviousTab");
	NextTab = CreateBinding(SETTINGS_TEXT("NextTab"), "UI_NextTab");
}

UKeyBindingSettingViewModel* UKeyBindingsSettingsViewModel::CreateBinding(const FText& BindingName, FName MappingName)
{
	UKeyBindingSettingViewModel* Binding = CreateSetting<UKeyBindingSettingViewModel>(BindingName);
	Binding->Configure(MappingName);

	// Like Language, a new key only takes effect on Apply, so a mistake can still be reverted with the old keys
	Binding->SetLivePreview(false);
	Binding->OnRebindRequested.AddUObject(this, &ThisClass::HandleRebindRequested);
	Bindings.Add(Binding);
	return Binding;
}

void UKeyBindingsSettingsViewModel::ResetToDefaults(const USettingsGameUserSettings& Defaults)
{
	for (UKeyBindingSettingViewModel* Binding : Bindings)
	{
		Binding->ResetToDefaults();
	}
}

UKeyBindingSettingViewModel* UKeyBindingsSettingsViewModel::FindBinding(FName MappingName) const
{
	const TObjectPtr<UKeyBindingSettingViewModel>* Found = Bindings.FindByPredicate([MappingName](const UKeyBindingSettingViewModel* Binding)
	{
		return Binding->GetMappingName() == MappingName;
	});
	return Found ? Found->Get() : nullptr;
}

void UKeyBindingsSettingsViewModel::SetReservedKeys(const TArray<FKey>& Keys)
{
	ReservedKeys = TSet<FKey>(Keys);
}

EKeyBindingResult UKeyBindingsSettingsViewModel::TryAssignKey(UKeyBindingSettingViewModel* Binding, EKeyBindingDevice Device, const FKey& NewKey)
{
	if (!Binding || !IsKeyForDevice(NewKey, Device))
	{
		return EKeyBindingResult::WrongDevice;
	}
	if (ReservedKeys.Contains(NewKey))
	{
		return EKeyBindingResult::Reserved;
	}

	const FKey OldKey = Binding->GetKey(Device);
	if (OldKey == NewKey)
	{
		return EKeyBindingResult::Unchanged;
	}

	// Swap with the binding that had the key, so no two actions share a key and none is left without one
	for (UKeyBindingSettingViewModel* Other : Bindings)
	{
		if (Other != Binding && Other->GetKey(Device) == NewKey)
		{
			Other->SetKey(Device, OldKey);
		}
	}

	Binding->SetKey(Device, NewKey);
	return EKeyBindingResult::Assigned;
}

bool UKeyBindingsSettingsViewModel::IsKeyForDevice(const FKey& Key, EKeyBindingDevice Device)
{
	// Analog axes and touch can't be a menu shortcut. A trigger still works, through its digital key
	if (!Key.IsValid() || Key.IsAxis1D() || Key.IsAxis2D() || Key.IsAxis3D() || Key.IsTouch() || Key.IsGesture())
	{
		return false;
	}

	if (Device == EKeyBindingDevice::Gamepad)
	{
		return Key.IsGamepadKey();
	}
	return !Key.IsGamepadKey() && !Key.IsMouseButton();
}

void UKeyBindingsSettingsViewModel::HandleRebindRequested(UKeyBindingSettingViewModel* Binding, EKeyBindingDevice Device)
{
	OnRebindRequested.Broadcast(Binding, Device);
}
