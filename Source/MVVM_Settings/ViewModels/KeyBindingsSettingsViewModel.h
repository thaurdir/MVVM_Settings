// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ViewModels/KeyBindingSettingViewModel.h"
#include "ViewModels/SettingsTabViewModelBase.h"
#include "KeyBindingsSettingsViewModel.generated.h"

UENUM(BlueprintType)
enum class EKeyBindingResult : uint8
{
	// The binding now uses the key. If another binding had it, that binding took this one's old key
	Assigned,
	// The binding already used the key
	Unchanged,
	// The key is kept for menu navigation, Accept, or Back
	Reserved,
	// The key belongs to the other device, or can't be bound (a mouse button or an analog axis)
	WrongDevice
};

/**
 * Viewmodel for the Key Bindings tab: the menu shortcuts the player can move to other keys.
 * The bindings are saved by Enhanced Input, not in GameUserSettings.ini, so USettingsInputSubsystem loads them
 * into this tab and applies them from it
 */
UCLASS(BlueprintType, DisplayName = "Key Bindings Settings Viewmodel")
class MVVM_SETTINGS_API UKeyBindingsSettingsViewModel : public USettingsTabViewModelBase
{
	GENERATED_BODY()

public:
	virtual void Initialize() override;
	
	virtual void LoadFromSettings(const USettingsGameUserSettings& UserSettings) override {}
	virtual void SaveToSettings(USettingsGameUserSettings& UserSettings) const override {}

	virtual void ResetToDefaults(const USettingsGameUserSettings& Defaults) override;

	const TArray<TObjectPtr<UKeyBindingSettingViewModel>>& GetBindings() const { return Bindings; }
	UKeyBindingSettingViewModel* FindBinding(FName MappingName) const;

	// Keys no binding can use, because the menu needs them for navigation, Accept, and Back
	void SetReservedKeys(const TArray<FKey>& Keys);

	/**
	 * Gives Binding's Device key to NewKey, if that key is allowed. A binding using NewKey on the same device swaps,
	 * taking Binding's old key, so every action keeps a key
	 */
	UFUNCTION(BlueprintCallable, Category = "Key Bindings")
	EKeyBindingResult TryAssignKey(UKeyBindingSettingViewModel* Binding, EKeyBindingDevice Device, const FKey& NewKey);

	// Whether Key could be bound to Device: a gamepad button for the gamepad, a keyboard key for the keyboard
	static bool IsKeyForDevice(const FKey& Key, EKeyBindingDevice Device);

	// Broadcast when any binding asks for a new key
	FOnKeyRebindRequested OnRebindRequested;

private:
	UKeyBindingSettingViewModel* CreateBinding(const FText& BindingName, FName MappingName);
	void HandleRebindRequested(UKeyBindingSettingViewModel* Binding, EKeyBindingDevice Device);

	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Key Bindings", meta = (AllowPrivateAccess))
	TObjectPtr<UKeyBindingSettingViewModel> OpenSettings;

	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Key Bindings", meta = (AllowPrivateAccess))
	TObjectPtr<UKeyBindingSettingViewModel> QuickSettings;

	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Key Bindings", meta = (AllowPrivateAccess))
	TObjectPtr<UKeyBindingSettingViewModel> Apply;

	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Key Bindings", meta = (AllowPrivateAccess))
	TObjectPtr<UKeyBindingSettingViewModel> Revert;

	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Key Bindings", meta = (AllowPrivateAccess))
	TObjectPtr<UKeyBindingSettingViewModel> Reset;

	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Key Bindings", meta = (AllowPrivateAccess))
	TObjectPtr<UKeyBindingSettingViewModel> PreviousTab;

	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Key Bindings", meta = (AllowPrivateAccess))
	TObjectPtr<UKeyBindingSettingViewModel> NextTab;

	// Every binding, in the order the tab shows them
	UPROPERTY(Transient)
	TArray<TObjectPtr<UKeyBindingSettingViewModel>> Bindings;

	TSet<FKey> ReservedKeys;
};
