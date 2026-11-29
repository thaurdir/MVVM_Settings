// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SettingsUISubsystem.generated.h"

class UTextScaleViewModel;

// Owns the UI-wide viewmodels and registers them in MVVM's global viewmodel collection
UCLASS()
class MVVM_SETTINGS_API USettingsUISubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UTextScaleViewModel* GetTextScaleViewModel() const { return TextScaleViewModel; }

private:
	UPROPERTY(Transient)
	TObjectPtr<UTextScaleViewModel> TextScaleViewModel;
};
