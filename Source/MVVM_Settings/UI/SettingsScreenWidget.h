// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "CommonInputTypeEnum.h"
#include "UObject/ObjectKey.h"
#include "SettingsScreenWidget.generated.h"

class UCommonActivatableWidgetStack;
class UConfirmationDialogWidget;
class USettingViewModelBase;
class USettingsViewModel;

// Base class for the settings screen (WBP_SettingsScreen)
UCLASS(Abstract, Blueprintable)
class MVVM_SETTINGS_API USettingsScreenWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	USettingsScreenWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintPure, Category = "Settings")
	USettingsViewModel* GetSettingsViewModel() const { return SettingsViewModel; }

	// Marks a tab switch in Unreal Insights traces. Call from the tab list's On Tab Selected
	UFUNCTION(BlueprintCallable, Category = "Settings|Profiling")
	void TraceTabSelected(FName TabNameId) const;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnActivated() override;
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	// With unsaved changes, asks before closing. Otherwise closes the screen
	virtual bool NativeOnHandleBackAction() override;

	// Shown when backing out with unsaved changes
	UPROPERTY(EditDefaultsOnly, Category = "Settings")
	TSubclassOf<UConfirmationDialogWidget> DiscardChangesDialogClass;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> DialogStack;

private:
	using FSettingHandler = void (USettingsScreenWidget::*)(USettingViewModelBase*);

	// Calls Handler when Setting changes, or on Apply instead if the setting has no live preview
	void BindPreview(USettingViewModelBase* Setting, FSettingHandler Handler);
	void HandlePreviewedSettingChanged(USettingViewModelBase* Setting);
	
	void HandleSettingsApplied(const TArray<USettingViewModelBase*>& ChangedSettings);

	void HandleDiscardChangesResult(bool bConfirmed);
	void HandleInputMethodChanged(ECommonInputType InputType);
	void HandleButtonPromptsChanged(USettingViewModelBase* Setting);
	void HandleLanguageChanged(USettingViewModelBase* Setting);
	void HandleTextSizeChanged(USettingViewModelBase* Setting);
	void HandleVolumeChanged(USettingViewModelBase* Setting);

	UPROPERTY(Transient)
	TObjectPtr<USettingsViewModel> SettingsViewModel;

	// The settings the screen applies itself, like volume and text size, and what applies each one
	TMap<TObjectKey<USettingViewModelBase>, FSettingHandler> PreviewHandlers;
};
