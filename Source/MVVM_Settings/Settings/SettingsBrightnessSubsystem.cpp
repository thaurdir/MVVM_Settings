// Fill out your copyright notice in the Description page of Project Settings.

#include "Settings/SettingsBrightnessSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Settings/SettingsGameUserSettings.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingsBrightnessSubsystem)

namespace SettingsBrightness
{
	constexpr float DefaultDisplayGamma = 2.2f;

	// How far each end of the slider moves the gamma from the default. Higher gamma is brighter
	constexpr float DisplayGammaRange = 0.5f;
}

USettingsBrightnessSubsystem* USettingsBrightnessSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<USettingsBrightnessSubsystem>() : nullptr;
}

void USettingsBrightnessSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (GEngine)
	{
		OriginalDisplayGamma = GEngine->DisplayGamma;
	}

	if (const USettingsGameUserSettings* UserSettings = USettingsGameUserSettings::Get())
	{
		SetBrightness(UserSettings->Brightness);
	}
}

void USettingsBrightnessSubsystem::Deinitialize()
{
	// The editor shares GEngine's gamma, so PIE's brightness would stay on the editor's viewports and UI
	if (GIsEditor && GEngine)
	{
		GEngine->DisplayGamma = OriginalDisplayGamma;
	}

	Super::Deinitialize();
}

void USettingsBrightnessSubsystem::SetBrightness(float Brightness)
{
	if (GEngine)
	{
		GEngine->DisplayGamma = ToDisplayGamma(Brightness);
	}
}

float USettingsBrightnessSubsystem::ToDisplayGamma(float Brightness)
{
	const float Offset = FMath::Clamp(Brightness, 0.0f, 1.0f) - DefaultBrightness;
	return SettingsBrightness::DefaultDisplayGamma + Offset * 2.0f * SettingsBrightness::DisplayGammaRange;
}
