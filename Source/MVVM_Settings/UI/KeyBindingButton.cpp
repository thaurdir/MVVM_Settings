// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/KeyBindingButton.h"

#include "CommonInputBaseTypes.h"
#include "CommonInputSubsystem.h"
#include "Components/Image.h"
#include "UI/SettingsTextBlock.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(KeyBindingButton)

void UKeyBindingButton::SetKey(const FKey& InKey)
{
	Key = InKey;
	RefreshKey();
}

void UKeyBindingButton::NativeConstruct()
{
	Super::NativeConstruct();

	// Changing the gamepad type counts as an input method change, so this also catches the Button Prompts option
	if (UCommonInputSubsystem* InputSubsystem = UCommonInputSubsystem::Get(GetOwningLocalPlayer()))
	{
		InputMethodChangedHandle = InputSubsystem->OnInputMethodChangedNative.AddUObject(this, &ThisClass::HandleInputMethodChanged);
	}
	RefreshKey();
}

void UKeyBindingButton::NativeDestruct()
{
	if (UCommonInputSubsystem* InputSubsystem = UCommonInputSubsystem::Get(GetOwningLocalPlayer()))
	{
		InputSubsystem->OnInputMethodChangedNative.Remove(InputMethodChangedHandle);
	}
	Super::NativeDestruct();
}

void UKeyBindingButton::HandleInputMethodChanged(ECommonInputType InputType)
{
	RefreshKey();
}

void UKeyBindingButton::RefreshKey()
{
	if (!KeyIcon || !KeyText)
	{
		return;
	}

	const UCommonInputSubsystem* InputSubsystem = UCommonInputSubsystem::Get(GetOwningLocalPlayer());
	const UCommonInputPlatformSettings* PlatformSettings = UCommonInputPlatformSettings::Get();

	// The icon follows the key's own device, not the one in use, so a keyboard key keeps its icon while a gamepad is active
	FSlateBrush Brush;
	const ECommonInputType KeyInputType = Key.IsGamepadKey() ? ECommonInputType::Gamepad : ECommonInputType::MouseAndKeyboard;
	const bool bHasIcon = Key.IsValid() && InputSubsystem && PlatformSettings
		&& PlatformSettings->TryGetInputBrush(Brush, Key, KeyInputType, InputSubsystem->GetCurrentGamepadName());

	if (bHasIcon)
	{
		KeyIcon->SetBrush(Brush);
	}
	else
	{
		KeyText->SetText(Key.IsValid() ? Key.GetDisplayName(false) : FText::GetEmpty());
	}
	KeyIcon->SetVisibility(bHasIcon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	KeyText->SetVisibility(bHasIcon ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}
