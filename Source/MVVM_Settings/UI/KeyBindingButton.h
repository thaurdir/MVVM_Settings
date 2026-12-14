// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonButtonBase.h"
#include "CommonInputTypeEnum.h"
#include "InputCoreTypes.h"
#include "KeyBindingButton.generated.h"

class UImage;
class USettingsTextBlock;

// A button showing one key of a key binding, as its icon from CommonUI's controller data.
UCLASS(Abstract, Blueprintable)
class MVVM_SETTINGS_API UKeyBindingButton : public UCommonButtonBase
{
	GENERATED_BODY()

public:
	// Bind to a key binding viewmodel's Keyboard Key or Gamepad Key
	UFUNCTION(BlueprintCallable, Category = "Key Binding")
	void SetKey(const FKey& InKey);

	UFUNCTION(BlueprintPure, Category = "Key Binding")
	const FKey& GetKey() const { return Key; }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, Category = "Key Binding", meta = (BindWidget))
	TObjectPtr<UImage> KeyIcon;

	UPROPERTY(BlueprintReadOnly, Category = "Key Binding", meta = (BindWidget))
	TObjectPtr<USettingsTextBlock> KeyText;

private:
	void HandleInputMethodChanged(ECommonInputType InputType);
	void RefreshKey();

	FKey Key;
	FDelegateHandle InputMethodChangedHandle;
};
