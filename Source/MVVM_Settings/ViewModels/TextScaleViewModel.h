// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "Settings/SettingsGameUserSettings.h"
#include "TextScaleViewModel.generated.h"

/**
 * Global viewmodel holding the menu's text scale. Registered in MVVM's global viewmodel collection
 * by USettingsUISubsystem, so any widget can bind to it.
 */
UCLASS(BlueprintType, DisplayName = "Text Scale Viewmodel")
class MVVM_SETTINGS_API UTextScaleViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	// Name to enter as the Global Viewmodel Identifier in a widget's Viewmodels panel
	static const FName ContextName;

	static float GetScaleForTextSize(ESettingsTextSize TextSize);

	float GetTextScale() const { return TextScale; }
	void SetTextSize(ESettingsTextSize TextSize);

private:
	UPROPERTY(BlueprintReadOnly, FieldNotify, Getter, Category = "Text Scale", meta = (AllowPrivateAccess))
	float TextScale = 1.0f;
};
