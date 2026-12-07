// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SettingsLanguageSubsystem.generated.h"

/**
 * Switches the game's language. Applies the saved language when the game starts, and any language on request,
 * which the settings screen uses to preview the Language setting live.
 */
UCLASS()
class MVVM_SETTINGS_API USettingsLanguageSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static USettingsLanguageSubsystem* Get(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	void SetLanguage(const FString& Culture);

	// Cultures with compiled game translations, sorted by their display names
	static TArray<FString> GetAvailableCultures();

	// Get a language's display name
	static FText GetDisplayName(const FString& Culture);

	// The index in Cultures that best matches Culture, falling back to its parents ("en" for "en-US"). INDEX_NONE if none match
	static int32 FindBestMatch(const FString& Culture, const TArray<FString>& Cultures);

	// The index in Cultures for the system's language, else the game's native language, else 0. INDEX_NONE if Cultures is empty
	static int32 FindDefault(const TArray<FString>& Cultures);
};
