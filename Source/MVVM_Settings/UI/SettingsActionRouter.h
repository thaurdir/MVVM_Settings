// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Input/CommonUIActionRouterBase.h"
#include "SettingsActionRouter.generated.h"

/**
 * Replaces CommonUI's action router so the gamepad's accept button does nothing on sliders and on rows that take focus themselves.
 */
UCLASS()
class MVVM_SETTINGS_API USettingsActionRouter : public UCommonUIActionRouterBase
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<FCommonAnalogCursor> MakeAnalogCursor() const override;
};
