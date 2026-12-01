// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "SettingRowWidget.generated.h"

/**
 * Base class for the settings row widgets. Highlights the row while anything inside it has focus
 * or the mouse is over it, so the slider and button rows share one focus state.
 * Up and down move between rows instead of by screen position, so focus never skips a row
 */
UCLASS(Abstract, Blueprintable)
class MVVM_SETTINGS_API USettingRowWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Setting Row")
	bool IsHighlighted() const { return bHighlighted; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual void NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual FNavigationReply NativeOnNavigation(const FGeometry& MyGeometry, const FNavigationEvent& InNavigationEvent, const FNavigationReply& InDefaultReply) override;

	// Called only when the highlight turns on or off
	UFUNCTION(BlueprintImplementableEvent, Category = "Setting Row")
	void OnHighlightChanged(bool bIsHighlighted);

private:
	void UpdateHighlight();

	// The Slate widget focus should go to when navigating into this row, or null if the row can't take focus now
	TSharedPtr<SWidget> GetNavigationTarget() const;

	// The next row in the parent panel that can take focus, wrapping at the ends. Step is +1 for down, -1 for up
	TSharedPtr<SWidget> FindAdjacentRowTarget(int32 Step) const;

	bool bInFocusPath = false;
	bool bHovered = false;
	bool bHighlighted = false;
};
