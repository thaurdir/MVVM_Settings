// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonGameViewportClient.h"
#include "SettingsGameViewportClient.generated.h"

/**
 * CommonUI's game viewport client with a trace scope and bookmark on each key press, for comparing the cost of
 * data table and Enhanced Input UI actions in Unreal Insights. CommonUI routes data table actions from InputKey
 */
UCLASS()
class MVVM_SETTINGS_API USettingsGameViewportClient : public UCommonGameViewportClient
{
	GENERATED_BODY()

public:
	virtual bool InputKey(const FInputKeyEventArgs& EventArgs) override;
};
