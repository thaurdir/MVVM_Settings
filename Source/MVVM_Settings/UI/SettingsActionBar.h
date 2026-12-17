// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Input/CommonBoundActionBar.h"
#include "SettingsActionBar.generated.h"

class UInputAction;

/**
 * Action bar that can keep some actions at its left edge, with the rest at its right edge.
 * The bar's own slot needs to fill the width for this to show
 */
UCLASS(meta = (DisplayName = "Settings Action Bar"))
class MVVM_SETTINGS_API USettingsActionBar : public UCommonBoundActionBar
{
	GENERATED_BODY()

protected:
	virtual UUserWidget* CreateActionButton(const FUIActionBindingHandle& BindingHandle) override;

	// Must come first in the bar's order. Everything after the last of these moves to the right
	UPROPERTY(EditAnywhere, Category = "Display")
	TArray<TObjectPtr<UInputAction>> LeftActions;
};
