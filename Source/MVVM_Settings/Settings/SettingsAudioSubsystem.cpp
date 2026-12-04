// Fill out your copyright notice in the Description page of Project Settings.

#include "Settings/SettingsAudioSubsystem.h"

#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Settings/SettingsAudioConfig.h"
#include "Settings/SettingsGameUserSettings.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingsAudioSubsystem)

DEFINE_LOG_CATEGORY_STATIC(LogSettingsAudio, Log, All);

USettingsAudioSubsystem* USettingsAudioSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	return World ? World->GetSubsystem<USettingsAudioSubsystem>() : nullptr;
}

bool USettingsAudioSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USettingsAudioSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	ApplySavedVolumes();
}

void USettingsAudioSubsystem::Deinitialize()
{
	if (bMixPushed && VolumeMix)
	{
		UGameplayStatics::PopSoundMixModifier(GetWorld(), VolumeMix);
		bMixPushed = false;
	}

	Super::Deinitialize();
}

void USettingsAudioSubsystem::ApplySavedVolumes()
{
	if (const USettingsGameUserSettings* UserSettings = USettingsGameUserSettings::Get())
	{
		FSettingsVolumes Volumes;
		Volumes.Master = UserSettings->MasterVolume;
		Volumes.Music = UserSettings->MusicVolume;
		Volumes.Effects = UserSettings->EffectsVolume;
		Volumes.Dialogue = UserSettings->DialogueVolume;
		ApplyVolumes(Volumes);
	}
}

void USettingsAudioSubsystem::ApplyVolumes(const FSettingsVolumes& Volumes)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(USettingsAudioSubsystem::ApplyVolumes);
	if (!EnsureMixPushed())
	{
		return;
	}

	UWorld* World = GetWorld();
	const USettingsAudioConfig* Config = GetDefault<USettingsAudioConfig>();

	auto SetClassVolume = [this, World](const TSoftObjectPtr<USoundClass>& ClassPtr, float Volume)
	{
		if (USoundClass* SoundClass = ClassPtr.LoadSynchronous())
		{
			// No fade, so dragging a slider changes the volume immediately. Children are included,
			// and overrides on a parent and child multiply, so Master also scales Music, Effects, and Dialogue
			UGameplayStatics::SetSoundMixClassOverride(World, VolumeMix, SoundClass, Volume, 1.0f, 0.0f, true);
		}
		else
		{
			UE_LOG(LogSettingsAudio, Warning, TEXT("A volume sound class isn't set in Project Settings > Game > Settings Audio."));
		}
	};

	SetClassVolume(Config->MasterClass, Volumes.Master);
	SetClassVolume(Config->MusicClass, Volumes.Music);
	SetClassVolume(Config->EffectsClass, Volumes.Effects);
	SetClassVolume(Config->DialogueClass, Volumes.Dialogue);
}

bool USettingsAudioSubsystem::EnsureMixPushed()
{
	if (!VolumeMix)
	{
		VolumeMix = GetDefault<USettingsAudioConfig>()->VolumeMix.LoadSynchronous();
		if (!VolumeMix)
		{
			UE_LOG(LogSettingsAudio, Warning, TEXT("No Volume Mix set in Project Settings > Game > Settings Audio, so the volume settings aren't applied."));
			return false;
		}
	}

	if (!bMixPushed)
	{
		UGameplayStatics::PushSoundMixModifier(GetWorld(), VolumeMix);
		bMixPushed = true;
	}
	return true;
}
