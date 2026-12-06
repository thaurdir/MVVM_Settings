// Fill out your copyright notice in the Description page of Project Settings.

#include "Settings/SettingsInputSubsystem.h"

#include "CommonInputBaseTypes.h"
#include "CommonInputSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "Framework/Application/SlateUser.h"
#include "Settings/SettingsGameUserSettings.h"
#include "Settings/SettingsInputConfig.h"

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
