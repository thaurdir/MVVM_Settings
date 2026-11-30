// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "SettingRowWidget.generated.h"

/**
 * Base class for the settings row widgets. Highlights the row while anything inside it has focus
 * or the mouse is over it, so the slider and button rows share one focus state
 */
UCLASS(Abstract, Blueprintable)
class MVVM_SETTINGS_API USettingRowWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Setting Row")
	bool IsHighlighted() const { return bHighlighted; }

protected:
	virtual void NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual void NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

	// Called only when the highlight turns on or off
	UFUNCTION(BlueprintImplementableEvent, Category = "Setting Row")
	void OnHighlightChanged(bool bIsHighlighted);

private:
	void UpdateHighlight();

	bool bInFocusPath = false;
	bool bHovered = false;
	bool bHighlighted = false;
};
