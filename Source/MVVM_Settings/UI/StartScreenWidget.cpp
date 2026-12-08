// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/StartScreenWidget.h"

#include "Input/CommonUIInputTypes.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(StartScreenWidget)

DEFINE_LOG_CATEGORY_STATIC(LogStartScreen, Log, All);

void UStartScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Registered on construct and unregistered on destruct, like CommonUI's Back action
	if (OpenSettingsAction.IsNull())
	{
		UE_LOG(LogStartScreen, Warning, TEXT("%s: Open Settings Action isn't set, so it won't show in the action bar."), *GetName());
		return;
	}

	FBindUIActionArgs BindArgs(OpenSettingsAction, /*bShouldDisplayInActionBar*/ true, FSimpleDelegate::CreateUObject(this, &ThisClass::OnOpenSettingsAction));
	OpenSettingsActionHandle = RegisterUIActionBinding(BindArgs);
}

void UStartScreenWidget::NativeDestruct()
{
	if (OpenSettingsActionHandle.IsValid())
	{
		// RemoveActionBinding only takes it off the screen. Unregister deletes it, so the next construct can register it again
		RemoveActionBinding(OpenSettingsActionHandle);
		OpenSettingsActionHandle.Unregister();
	}

	Super::NativeDestruct();
}
