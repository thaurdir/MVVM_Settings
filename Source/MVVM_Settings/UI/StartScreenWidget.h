// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/MenuScreenWidget.h"
#include "StartScreenWidget.generated.h"

class UCommonActivatableWidgetStack;
class UConfirmationDialogWidget;

// Base class for the start screen (WBP_StartScreen). Puts Open Settings, Quick Settings, and Exit in the screen's action bar
UCLASS(Abstract, Blueprintable)
class MVVM_SETTINGS_API UStartScreenWidget : public UMenuScreenWidget
{
	GENERATED_BODY()

public:
	UStartScreenWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// Back is this screen's Exit, so it asks before quitting instead of closing the screen
	virtual bool NativeOnHandleBackAction() override;
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Start Screen")
	void OnOpenSettingsAction();
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Start Screen")
	void OnQuickSettingsAction();

	UPROPERTY(EditDefaultsOnly, Category = "Start Screen")
	TObjectPtr<UInputAction> OpenSettingsAction;

	UPROPERTY(EditDefaultsOnly, Category = "Start Screen")
	TObjectPtr<UInputAction> QuickSettingsAction;

	// Asks before quitting the game
	UPROPERTY(EditDefaultsOnly, Category = "Start Screen")
	TSubclassOf<UConfirmationDialogWidget> ExitDialogClass;

	// Where the exit dialog opens over this screen
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> DialogStack;

private:
	void HandleExitResult(bool bConfirmed);

	FUIActionBindingHandle OpenSettingsActionHandle;
	FUIActionBindingHandle QuickSettingsActionHandle;
};
