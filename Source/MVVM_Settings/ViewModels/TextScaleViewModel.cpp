// Fill out your copyright notice in the Description page of Project Settings.

#include "ViewModels/TextScaleViewModel.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(TextScaleViewModel)

const FName UTextScaleViewModel::ContextName(TEXT("TextScale"));

float UTextScaleViewModel::GetScaleForTextSize(ESettingsTextSize TextSize)
{
	switch (TextSize)
	{
		case ESettingsTextSize::Small:		return 0.85f;
		case ESettingsTextSize::Large:		return 1.2f;
		case ESettingsTextSize::ExtraLarge:	return 1.4f;
		default:							return 1.0f;
	}
}

void UTextScaleViewModel::SetTextSize(ESettingsTextSize TextSize)
{
	UE_MVVM_SET_PROPERTY_VALUE(TextScale, GetScaleForTextSize(TextSize));
}
