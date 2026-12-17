// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/SettingsActionBar.h"

#include "Blueprint/UserWidget.h"
#include "Input/UIActionBinding.h"
#include "InputAction.h"
#include "Widgets/SBoxPanel.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingsActionBar)

UUserWidget* USettingsActionBar::CreateActionButton(const FUIActionBindingHandle& BindingHandle)
{
	UUserWidget* Button = Super::CreateActionButton(BindingHandle);

	const TSharedPtr<FUIActionBinding> Binding = FUIActionBinding::FindBinding(BindingHandle);
	if (Button && Binding && LeftActions.Contains(Binding->InputAction.Get())
		&& GetBoxType() == EDynamicBoxType::Horizontal && MyPanelWidget.IsValid() && MyPanelWidget->GetChildren()->Num() > 0)
	{
		// The newest button is in the last slot. Letting that slot take the spare width pushes the later ones to the right
		SHorizontalBox& Box = static_cast<SHorizontalBox&>(*MyPanelWidget);
		SHorizontalBox::FSlot& ButtonSlot = Box.GetSlot(Box.NumSlots() - 1);
		ButtonSlot.SetFillWidth(1.0f);
		ButtonSlot.SetHorizontalAlignment(HAlign_Left);
	}

	return Button;
}
