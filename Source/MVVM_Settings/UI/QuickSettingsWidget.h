// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/SettingsScreenBase.h"
#include "QuickSettingsWidget.generated.h"

/**
 * Base class for the quick settings panel (WBP_QuickSettingsScreen): a few rows bound to the same root viewmodel as the
 * full settings screen, so a change made here shows there too.
 */
UCLASS(Abstract, Blueprintable)
class MVVM_SETTINGS_API UQuickSettingsWidget : public USettingsScreenBase
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// Called when the All Settings action is pressed, or clicked in the action bar
	UFUNCTION(BlueprintImplementableEvent, Category = "Quick Settings")
	void OnAllSettingsAction();

	UPROPERTY(EditDefaultsOnly, Category = "Quick Settings", meta = (RowType = "/Script/CommonUI.CommonInputActionDataBase"))
	FDataTableRowHandle AllSettingsAction;

private:
	FUIActionBindingHandle AllSettingsActionHandle;
};
