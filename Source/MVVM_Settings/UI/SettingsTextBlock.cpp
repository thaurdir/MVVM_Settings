// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/SettingsTextBlock.h"

#include "Widgets/Text/STextBlock.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingsTextBlock)

void USettingsTextBlock::SetTextScale(float NewTextScale)
{
	NewTextScale = FMath::Max(NewTextScale, 0.1f);
	if (TextScale != NewTextScale)
	{
		TextScale = NewTextScale;
		ApplyTextScale();
	}
}

void USettingsTextBlock::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyTextScale();
}

void USettingsTextBlock::OnFontChanged()
{
	Super::OnFontChanged();
	ApplyTextScale();
}

void USettingsTextBlock::ApplyTextScale() const
{
	if (MyTextBlock.IsValid())
	{
		// Scale the Slate widget's font only, so the UMG Font property keeps the base size
		FSlateFontInfo ScaledFont = GetFont();
		ScaledFont.Size *= TextScale;
		MyTextBlock->SetFont(ScaledFont);
	}
}
