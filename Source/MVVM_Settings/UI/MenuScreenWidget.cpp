// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/MenuScreenWidget.h"

#include "Input/CommonUIInputTypes.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(MenuScreenWidget)

DEFINE_LOG_CATEGORY_STATIC(LogMenuScreen, Log, All);

FUIActionBindingHandle UMenuScreenWidget::RegisterActionBarAction(const FDataTableRowHandle& Action, const FSimpleDelegate& OnExecute)
{
	if (Action.IsNull())
	{
		UE_LOG(LogMenuScreen, Warning, TEXT("%s: an action row isn't set in Class Defaults, so it won't show in the action bar."), *GetName());
		return FUIActionBindingHandle();
	}

	return RegisterUIActionBinding(FBindUIActionArgs(Action, /*bShouldDisplayInActionBar*/ true, OnExecute));
}

void UMenuScreenWidget::UnregisterActionBarAction(FUIActionBindingHandle& Handle)
{
	if (Handle.IsValid())
	{
		// RemoveActionBinding only takes it off the screen. Unregister deletes it, or registering the same action again fails as a duplicate
		RemoveActionBinding(Handle);
		Handle.Unregister();
	}
}
