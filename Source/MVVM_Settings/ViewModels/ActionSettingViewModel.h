// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ViewModels/SettingViewModelBase.h"
#include "ActionSettingViewModel.generated.h"

class UActionSettingViewModel;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnSettingActivated, UActionSettingViewModel* /*Setting*/);

// A row with a button that does something instead of holding a value
UCLASS(BlueprintType, DisplayName = "Action Setting Viewmodel")
class MVVM_SETTINGS_API UActionSettingViewModel : public USettingViewModelBase
{
	GENERATED_BODY()

public:
	void Configure(const FText& InButtonText);

	const FText& GetButtonText() const { return ButtonText; }
	
	UFUNCTION(BlueprintCallable, Category = "Setting")
	void Activate();

	virtual bool IsDirty() const override { return false; }
	virtual void RevertToBaseline() override {}
	virtual void CommitBaseline() override {}

	FOnSettingActivated OnActivated;

private:
	UPROPERTY(BlueprintReadOnly, FieldNotify, Getter, Category = "Setting", meta = (AllowPrivateAccess))
	FText ButtonText;
};
