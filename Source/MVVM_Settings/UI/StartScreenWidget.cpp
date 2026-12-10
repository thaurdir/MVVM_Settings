// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/StartScreenWidget.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(StartScreenWidget)

void UStartScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Registered on construct and unregistered on destruct, like CommonUI's Back action
	OpenSettingsActionHandle = RegisterActionBarAction(OpenSettingsAction, FSimpleDelegate::CreateUObject(this, &ThisClass::OnOpenSettingsAction));
	QuickSettingsActionHandle = RegisterActionBarAction(QuickSettingsAction, FSimpleDelegate::CreateUObject(this, &ThisClass::OnQuickSettingsAction));
}

void UStartScreenWidget::NativeDestruct()
{
	UnregisterActionBarAction(OpenSettingsActionHandle);
	UnregisterActionBarAction(QuickSettingsActionHandle);

	Super::NativeDestruct();
}
