// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "ViewModels/SettingViewModelBase.h"
#include "KeyBindingSettingViewModel.generated.h"

class UKeyBindingSettingViewModel;

UENUM(BlueprintType)
enum class EKeyBindingDevice : uint8
{
	Keyboard,
	Gamepad
};

// One device's key for a binding, and the key it resets to
USTRUCT()
struct FKeyBindingKeys
{
	GENERATED_BODY()

	FKey Keyboard;
	FKey Gamepad;
	FKey DefaultKeyboard;
	FKey DefaultGamepad;
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnKeyRebindRequested, UKeyBindingSettingViewModel* /*Setting*/, EKeyBindingDevice /*Device*/);

// A row for one remappable action, with a keyboard key and a gamepad key.
UCLASS(BlueprintType, DisplayName = "Key Binding Setting Viewmodel")
class MVVM_SETTINGS_API UKeyBindingSettingViewModel : public USettingViewModelBase
{
	GENERATED_BODY()

public:
	void Configure(FName InMappingName);

	FName GetMappingName() const { return MappingName; }

	const FKey& GetKeyboardKey() const { return KeyboardKey; }
	const FKey& GetGamepadKey() const { return GamepadKey; }
	const FKey& GetKey(EKeyBindingDevice Device) const;
	const FKey& GetDefaultKey(EKeyBindingDevice Device) const;
	
	void SetKey(EKeyBindingDevice Device, const FKey& NewKey);
	void LoadKeys(const FKeyBindingKeys& Keys);
	void ResetToDefaults();
	
	UFUNCTION(BlueprintCallable, Category = "Setting")
	void RequestRebind(EKeyBindingDevice Device);

	virtual bool IsDirty() const override;
	virtual void RevertToBaseline() override;
	virtual void CommitBaseline() override;

	FOnKeyRebindRequested OnRebindRequested;

private:
	FName MappingName;

	UPROPERTY(BlueprintReadOnly, FieldNotify, Getter, Category = "Setting", meta = (AllowPrivateAccess))
	FKey KeyboardKey;

	UPROPERTY(BlueprintReadOnly, FieldNotify, Getter, Category = "Setting", meta = (AllowPrivateAccess))
	FKey GamepadKey;

	FKey DefaultKeyboardKey;
	FKey DefaultGamepadKey;

	FKey BaselineKeyboardKey;
	FKey BaselineGamepadKey;
};
