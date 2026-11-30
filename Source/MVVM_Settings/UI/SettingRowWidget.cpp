// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/SettingRowWidget.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingRowWidget)

void USettingRowWidget::NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnAddedToFocusPath(InFocusEvent);
	bInFocusPath = true;
	UpdateHighlight();
}

void USettingRowWidget::NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnRemovedFromFocusPath(InFocusEvent);
	bInFocusPath = false;
	UpdateHighlight();
}

void USettingRowWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	bHovered = true;
	UpdateHighlight();
}

void USettingRowWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	bHovered = false;
	UpdateHighlight();
}

void USettingRowWidget::UpdateHighlight()
{
	const bool bShouldHighlight = bInFocusPath || bHovered;
	if (bHighlighted != bShouldHighlight)
	{
		bHighlighted = bShouldHighlight;
		OnHighlightChanged(bHighlighted);
	}
}
