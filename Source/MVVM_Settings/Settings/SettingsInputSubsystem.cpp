// Fill out your copyright notice in the Description page of Project Settings.

#include "Settings/SettingsInputSubsystem.h"

#include "CommonInputBaseTypes.h"
#include "CommonInputSubsystem.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Framework/Application/SlateUser.h"
#include "GameFramework/InputSettings.h"
#include "Settings/SettingsGameUserSettings.h"
#include "Settings/SettingsInputConfig.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "ViewModels/KeyBindingsSettingsViewModel.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingsInputSubsystem)

DEFINE_LOG_CATEGORY_STATIC(LogSettingsInput, Log, All);

USettingsInputSubsystem* USettingsInputSubsystem::Get(const ULocalPlayer* LocalPlayer)
{
	return LocalPlayer ? LocalPlayer->GetSubsystem<USettingsInputSubsystem>() : nullptr;
}

void USettingsInputSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	CommonInputSubsystem = Collection.InitializeDependency<UCommonInputSubsystem>();
	if (!CommonInputSubsystem)
	{
		return;
	}

	AutoGamepadName = CommonInputSubsystem->GetCurrentGamepadName();
	// Not removed in Deinitialize: CommonInput may already have shut down its preprocessor, and AddUObject skips a destroyed listener
	CommonInputSubsystem->GetOnGamepadChangeDetected().AddUObject(this, &ThisClass::HandleGamepadChangeDetected);

	if (const USettingsGameUserSettings* UserSettings = USettingsGameUserSettings::Get())
	{
		SetButtonPrompts(UserSettings->ButtonPrompts);
	}
}

void USettingsInputSubsystem::Deinitialize()
{
	CommonInputSubsystem = nullptr;
	Super::Deinitialize();
}

void USettingsInputSubsystem::SetButtonPrompts(ESettingsButtonPrompts ButtonPrompts)
{
	ChosenGamepadName = GetDefault<USettingsInputConfig>()->GetGamepadName(ButtonPrompts);
	ApplyGamepadName(ChosenGamepadName.IsNone() ? AutoGamepadName : ChosenGamepadName);
}

namespace SettingsInput
{
	FMapPlayerKeyArgs MakeKeyArgs(FName MappingName, EKeyBindingDevice Device)
	{
		// USettingsEnhancedInputUserSettings gives each device its own slots, so both keys are in slot First
		FMapPlayerKeyArgs Args;
		Args.MappingName = MappingName;
		Args.Slot = EPlayerMappableKeySlot::First;
		Args.HardwareDeviceId = (Device == EKeyBindingDevice::Gamepad
			? FHardwareDeviceIdentifier::DefaultGamepad
			: FHardwareDeviceIdentifier::DefaultKeyboardAndMouse).HardwareDeviceIdentifier;
		return Args;
	}
}

UEnhancedInputUserSettings* USettingsInputSubsystem::GetEnhancedInputUserSettings() const
{
	const UEnhancedInputLocalPlayerSubsystem* EnhancedInput = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	UEnhancedInputUserSettings* Settings = EnhancedInput ? EnhancedInput->GetUserSettings() : nullptr;
	if (!Settings)
	{
		UE_LOG(LogSettingsInput, Warning, TEXT("No Enhanced Input user settings, so key bindings can't be loaded or saved. Turn on Enable User Settings in Project Settings → Engine → Enhanced Input."));
	}
	return Settings;
}

void USettingsInputSubsystem::LoadKeyBindings(UKeyBindingsSettingsViewModel& KeyBindings) const
{
	KeyBindings.SetReservedKeys(GetDefault<USettingsInputConfig>()->ReservedKeys);

	const UEnhancedInputUserSettings* Settings = GetEnhancedInputUserSettings();
	const UEnhancedPlayerMappableKeyProfile* Profile = Settings ? Settings->GetActiveKeyProfile() : nullptr;
	if (!Profile)
	{
		return;
	}

	for (UKeyBindingSettingViewModel* Binding : KeyBindings.GetBindings())
	{
		const FPlayerKeyMapping* Keyboard = Profile->FindKeyMapping(SettingsInput::MakeKeyArgs(Binding->GetMappingName(), EKeyBindingDevice::Keyboard));
		const FPlayerKeyMapping* Gamepad = Profile->FindKeyMapping(SettingsInput::MakeKeyArgs(Binding->GetMappingName(), EKeyBindingDevice::Gamepad));
		if (!Keyboard || !Gamepad)
		{
			UE_LOG(LogSettingsInput, Warning,
				TEXT("'%s' is missing a keyboard or gamepad key in Enhanced Input's user settings. Check that its mapping context has Register With User Settings on, and that the Input Action's Player Mappable Key Settings name matches."),
				*Binding->GetMappingName().ToString());
		}

		FKeyBindingKeys Keys;
		Keys.Keyboard = Keyboard ? Keyboard->GetCurrentKey() : EKeys::Invalid;
		Keys.DefaultKeyboard = Keyboard ? Keyboard->GetDefaultKey() : EKeys::Invalid;
		Keys.Gamepad = Gamepad ? Gamepad->GetCurrentKey() : EKeys::Invalid;
		Keys.DefaultGamepad = Gamepad ? Gamepad->GetDefaultKey() : EKeys::Invalid;
		Binding->LoadKeys(Keys);
	}
}

void USettingsInputSubsystem::ApplyKeyBindings(const UKeyBindingsSettingsViewModel& KeyBindings) const
{
	UEnhancedInputUserSettings* Settings = GetEnhancedInputUserSettings();
	if (!Settings)
	{
		return;
	}

	for (const UKeyBindingSettingViewModel* Binding : KeyBindings.GetBindings())
	{
		for (const EKeyBindingDevice Device : { EKeyBindingDevice::Keyboard, EKeyBindingDevice::Gamepad })
		{
			// Not deferred: that needs the settings' world, and as a save game they have none, so the mappings never
			// rebuilt. Each broadcast only marks a rebuild for Enhanced Input's next tick, so it still rebuilds once
			FMapPlayerKeyArgs Args = SettingsInput::MakeKeyArgs(Binding->GetMappingName(), Device);
			Args.NewKey = Binding->GetKey(Device);

			FGameplayTagContainer FailureReason;
			Settings->MapPlayerKey(Args, FailureReason);
			if (!FailureReason.IsEmpty())
			{
				UE_LOG(LogSettingsInput, Warning, TEXT("Couldn't map '%s' to %s: %s"),
					*Binding->GetMappingName().ToString(), *Args.NewKey.ToString(), *FailureReason.ToStringSimple());
			}
		}
	}

	Settings->ApplySettings();
	Settings->AsyncSaveSettings();
}

void USettingsInputSubsystem::HandleGamepadChangeDetected(FName DetectedGamepadName)
{
	AutoGamepadName = DetectedGamepadName;

	// CommonUI has already switched to the detected gamepad, so switch back to the chosen one
	if (!ChosenGamepadName.IsNone())
	{
		ApplyGamepadName(ChosenGamepadName);
	}
}

void USettingsInputSubsystem::ApplyGamepadName(FName GamepadName)
{
	const UCommonInputPlatformSettings* PlatformSettings = UCommonInputPlatformSettings::Get();
	if (!CommonInputSubsystem || !PlatformSettings || !PlatformSettings->CanChangeGamepadType())
	{
		return;
	}

	if (PlatformSettings->GetControllerDataForInputType(ECommonInputType::Gamepad, GamepadName).IsEmpty())
	{
		UE_LOG(LogSettingsInput, Warning,
			TEXT("No controller data for gamepad '%s' on this platform, so its prompts would have no icons. Add it in Project Settings → Common Input Settings → Platform Input."),
			*GamepadName.ToString());
		return;
	}

	if (CommonInputSubsystem->GetCurrentGamepadName() == GamepadName)
	{
		return;
	}

	// Changing the gamepad type counts as an input method change, so CommonUI refocuses the active screen's
	// desired focus target. Put focus back where it was, so the player stays on the row they changed
	const TSharedPtr<FSlateUser> SlateUser = GetLocalPlayer() ? GetLocalPlayer()->GetSlateUser() : nullptr;
	const TSharedPtr<SWidget> FocusedWidget = SlateUser ? SlateUser->GetFocusedWidget() : nullptr;

	CommonInputSubsystem->SetGamepadInputType(GamepadName);

	if (FocusedWidget && SlateUser->GetFocusedWidget() != FocusedWidget)
	{
		SlateUser->SetFocus(FocusedWidget.ToSharedRef());
	}
}
