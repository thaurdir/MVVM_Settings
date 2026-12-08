// Fill out your copyright notice in the Description page of Project Settings.

#include "ViewModels/ActionSettingViewModel.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ActionSettingViewModel)

void UActionSettingViewModel::Configure(const FText& InButtonText)
{
	UE_MVVM_SET_PROPERTY_VALUE(ButtonText, InButtonText);
}

void UActionSettingViewModel::Activate()
{
	if (IsEditable())
	{
		OnActivated.Broadcast(this);
	}
}
