// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Input/CommonBoundActionButton.h"
#include "SettingsActionButton.generated.h"

class UInputAction;

/**
 * Action bar button that gives the main actions, like Apply, their own style.
 * The bar creates every button from one class, so the style has to depend on the action
 */
UCLASS(Abstract, Blueprintable)
class MVVM_SETTINGS_API USettingsActionButton : public UCommonBoundActionButton
{
	GENERATED_BODY()

public:
	virtual void SetRepresentedAction(FUIActionBindingHandle InBindingHandle) override;

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(EditDefaultsOnly, Category = "Action Button")
	TArray<TObjectPtr<UInputAction>> PrimaryActions;

	// Used for Primary Actions. Every other action uses the button's own style
	UPROPERTY(EditDefaultsOnly, Category = "Action Button")
	TSubclassOf<UCommonButtonStyle> PrimaryStyle;

private:
	UPROPERTY(Transient)
	TSubclassOf<UCommonButtonStyle> DefaultStyle;
};
