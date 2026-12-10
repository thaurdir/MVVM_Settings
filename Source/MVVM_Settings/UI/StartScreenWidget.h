// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/MenuScreenWidget.h"
#include "StartScreenWidget.generated.h"

// Base class for the start screen (WBP_StartScreen). Puts Open Settings and Quick Settings in the screen's action bar
UCLASS(Abstract, Blueprintable)
class MVVM_SETTINGS_API UStartScreenWidget : public UMenuScreenWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Start Screen")
	void OnOpenSettingsAction();
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Start Screen")
	void OnQuickSettingsAction();

	UPROPERTY(EditDefaultsOnly, Category = "Start Screen", meta = (RowType = "/Script/CommonUI.CommonInputActionDataBase"))
	FDataTableRowHandle OpenSettingsAction;

	UPROPERTY(EditDefaultsOnly, Category = "Start Screen", meta = (RowType = "/Script/CommonUI.CommonInputActionDataBase"))
	FDataTableRowHandle QuickSettingsAction;

private:
	FUIActionBindingHandle OpenSettingsActionHandle;
	FUIActionBindingHandle QuickSettingsActionHandle;
};
