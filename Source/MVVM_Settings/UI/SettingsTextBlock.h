// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonTextBlock.h"
#include "SettingsTextBlock.generated.h"

/**
 * CommonTextBlock whose font size is multiplied by TextScale. The font set in the designer (or by
 * the style) stays the base size; only the displayed size changes, so layouts reflow around it.
 * Bind TextScale to the Text Scale Viewmodel.
 */
UCLASS(meta = (DisplayName = "Settings Text Block"))
class MVVM_SETTINGS_API USettingsTextBlock : public UCommonTextBlock
{
	GENERATED_BODY()

public:
	float GetTextScale() const { return TextScale; }

	UFUNCTION(BlueprintSetter, Category = "Text Scale")
	void SetTextScale(float NewTextScale);

protected:
	virtual void SynchronizeProperties() override;
	virtual void OnFontChanged() override;

private:
	void ApplyTextScale() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetTextScale, Getter, Category = "Text Scale", meta = (ClampMin = "0.1", AllowPrivateAccess))
	float TextScale = 1.0f;
};
