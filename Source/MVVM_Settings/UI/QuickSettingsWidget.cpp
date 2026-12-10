// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/QuickSettingsWidget.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(QuickSettingsWidget)

void UQuickSettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	AllSettingsActionHandle = RegisterActionBarAction(AllSettingsAction, FSimpleDelegate::CreateUObject(this, &ThisClass::OnAllSettingsAction));
}

void UQuickSettingsWidget::NativeDestruct()
{
	UnregisterActionBarAction(AllSettingsActionHandle);
	Super::NativeDestruct();
}
