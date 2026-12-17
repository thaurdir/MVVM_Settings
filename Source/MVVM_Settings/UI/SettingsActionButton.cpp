// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/SettingsActionButton.h"

#include "Input/UIActionBinding.h"
#include "InputAction.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingsActionButton)

void USettingsActionButton::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (const UCommonButtonStyle* InitialStyle = GetStyle())
	{
		DefaultStyle = InitialStyle->GetClass();
	}
}

void USettingsActionButton::SetRepresentedAction(FUIActionBindingHandle InBindingHandle)
{
	Super::SetRepresentedAction(InBindingHandle);

	const TSharedPtr<FUIActionBinding> Binding = FUIActionBinding::FindBinding(InBindingHandle);
	const bool bPrimary = Binding && PrimaryActions.Contains(Binding->InputAction.Get());

	// The bar reuses its buttons for other actions, so the default style has to be put back too
	SetStyle(bPrimary && PrimaryStyle ? PrimaryStyle : DefaultStyle);
}
