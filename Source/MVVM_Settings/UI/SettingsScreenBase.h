// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "FieldNotificationId.h"
#include "UI/MenuScreenWidget.h"
#include "SettingsScreenBase.generated.h"

class UCommonActivatableWidgetStack;
class UConfirmationDialogWidget;
class USettingsViewModel;

// Base class for every screen that edits settings (the full settings screen and quick settings), so they save the same way.
UCLASS(Abstract)
class MVVM_SETTINGS_API USettingsScreenBase : public UMenuScreenWidget
{
	GENERATED_BODY()

public:
	USettingsScreenBase(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintPure, Category = "Settings")
	USettingsViewModel* GetSettingsViewModel() const { return SettingsViewModel; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	// With unsaved changes, asks before closing. Otherwise, closes the screen
	virtual bool NativeOnHandleBackAction() override;

	// Shown when backing out with unsaved changes
	UPROPERTY(EditDefaultsOnly, Category = "Settings")
	TSubclassOf<UConfirmationDialogWidget> DiscardChangesDialogClass;

	// Where dialogs open over this screen, like the discard changes dialog
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> DialogStack;

	// Shown in the action bar while there are unsaved changes. Their order in the bar comes from each row's Nav Bar Priority
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Actions", meta = (RowType = "/Script/CommonUI.CommonInputActionDataBase"))
	FDataTableRowHandle ApplyAction;

	UPROPERTY(EditDefaultsOnly, Category = "Settings|Actions", meta = (RowType = "/Script/CommonUI.CommonInputActionDataBase"))
	FDataTableRowHandle RevertAction;

	// Shared with every other settings view through USettingsMenuSubsystem
	UPROPERTY(Transient)
	TObjectPtr<USettingsViewModel> SettingsViewModel;

private:
	// Shows Apply and Revert only while there's something to apply or revert
	void UpdateUnsavedChangesActions();
	void HandleUnsavedChangesChanged(UObject* ViewModel, UE::FieldNotification::FFieldId FieldId);

	void HandleDiscardChangesResult(bool bConfirmed);

	FUIActionBindingHandle ApplyActionHandle;
	FUIActionBindingHandle RevertActionHandle;
	
	bool bConstructed = false;
};
