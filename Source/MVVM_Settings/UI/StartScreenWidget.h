// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Engine/DataTable.h"
#include "Input/UIActionBindingHandle.h"
#include "StartScreenWidget.generated.h"

/**
 * Base class for the start screen (WBP_StartScreen). 
 * 
 * Puts the Open Settings action in the screen's action bar since CommonUI can only register data table actions from C++
 */
UCLASS(Abstract, Blueprintable)
class MVVM_SETTINGS_API UStartScreenWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// Called when the Open Settings action is pressed, or clicked in the action bar
	UFUNCTION(BlueprintImplementableEvent, Category = "Start Screen")
	void OnOpenSettingsAction();

	UPROPERTY(EditDefaultsOnly, Category = "Start Screen", meta = (RowType = "/Script/CommonUI.CommonInputActionDataBase"))
	FDataTableRowHandle OpenSettingsAction;

private:
	FUIActionBindingHandle OpenSettingsActionHandle;
};
