// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "SettingsAudioConfig.generated.h"

class USoundClass;
class USoundMix;

/**
 * The sound mix and sound classes the Audio tab's volume sliders control.
 * Set in Project Settings → Game → Settings Audio, saved to DefaultGame.ini
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Settings Audio"))
class MVVM_SETTINGS_API USettingsAudioConfig : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	USettingsAudioConfig();

	// Pushed once per world. The volumes are added to it as per-class overrides, so it needs no class effects of its own
	UPROPERTY(Config, EditAnywhere, Category = "Volume")
	TSoftObjectPtr<USoundMix> VolumeMix;

	// Each override applies to the class's children too, so Master scales every sound
	UPROPERTY(Config, EditAnywhere, Category = "Volume")
	TSoftObjectPtr<USoundClass> MasterClass;

	UPROPERTY(Config, EditAnywhere, Category = "Volume")
	TSoftObjectPtr<USoundClass> MusicClass;

	UPROPERTY(Config, EditAnywhere, Category = "Volume")
	TSoftObjectPtr<USoundClass> EffectsClass;

	UPROPERTY(Config, EditAnywhere, Category = "Volume")
	TSoftObjectPtr<USoundClass> DialogueClass;
};
