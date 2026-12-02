// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SettingsAudioSubsystem.generated.h"

class USoundMix;

// The four volume settings, 0-1
struct FSettingsVolumes
{
	float Master = 1.0f;
	float Music = 1.0f;
	float Effects = 1.0f;
	float Dialogue = 1.0f;
};

/**
 * Applies the volume settings to the sound classes in USettingsAudioConfig through a sound mix.
 * Applies the saved volumes when each game world begins play, and any volumes on request,
 * which the settings screen uses to preview the sliders live
 */
UCLASS()
class MVVM_SETTINGS_API USettingsAudioSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static USettingsAudioSubsystem* Get(const UObject* WorldContextObject);

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	// Applies the volumes saved in GameUserSettings.ini
	void ApplySavedVolumes();

	// Applies these volumes right away, without saving them
	void ApplyVolumes(const FSettingsVolumes& Volumes);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	// Loads the mix and pushes it to the world's audio device the first time. Returns false if no mix is set
	bool EnsureMixPushed();

	UPROPERTY(Transient)
	TObjectPtr<USoundMix> VolumeMix;

	bool bMixPushed = false;
};
