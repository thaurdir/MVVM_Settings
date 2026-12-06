// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "SettingsInputSubsystem.generated.h"

class UCommonInputSubsystem;
enum class ESettingsButtonPrompts : uint8;

/**
 * Applies the Button Prompts setting to CommonUI's gamepad type for one local player.
 * Applies the saved choice when the player is created, and any choice on request,
 * which the settings screen uses to preview the option live.
 * A chosen gamepad stays chosen when CommonUI detects a different controller; Auto goes back to what it detected
 */
UCLASS()
class MVVM_SETTINGS_API USettingsInputSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	static USettingsInputSubsystem* Get(const ULocalPlayer* LocalPlayer);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	void SetButtonPrompts(ESettingsButtonPrompts ButtonPrompts);

private:
	void HandleGamepadChangeDetected(FName DetectedGamepadName);
	void ApplyGamepadName(FName GamepadName);

	UPROPERTY(Transient)
	TObjectPtr<UCommonInputSubsystem> CommonInputSubsystem;
	
	FName AutoGamepadName;
	
	FName ChosenGamepadName;
};
