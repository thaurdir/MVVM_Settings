// Fill out your copyright notice in the Description page of Project Settings.

#include "Settings/SettingsLanguageSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/TextLocalizationManager.h"
#include "Settings/SettingsGameUserSettings.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingsLanguageSubsystem)

DEFINE_LOG_CATEGORY_STATIC(LogSettingsLanguage, Log, All);

USettingsLanguageSubsystem* USettingsLanguageSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<USettingsLanguageSubsystem>() : nullptr;
}

void USettingsLanguageSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// PIE starts in the editor's preview language and ignores the saved one, so apply it here. Empty means never chosen: keep the system's
	const USettingsGameUserSettings* UserSettings = USettingsGameUserSettings::Get();
	if (UserSettings && !UserSettings->Language.IsEmpty())
	{
		const TArray<FString> Cultures = GetAvailableCultures();
		const int32 Index = FindBestMatch(UserSettings->Language, Cultures);
		if (Cultures.IsValidIndex(Index))
		{
			SetLanguage(Cultures[Index]);
		}
	}
}

void USettingsLanguageSubsystem::SetLanguage(const FString& Culture)
{
#if WITH_EDITOR
	if (GIsEditor)
	{
		// Changes only game text. PIE turns the preview off when it ends
		FTextLocalizationManager::Get().EnableGameLocalizationPreview(Culture);
		return;
	}
#endif

	if (!FInternationalization::Get().SetCurrentLanguage(Culture))
	{
		UE_LOG(LogSettingsLanguage, Warning, TEXT("Couldn't switch the language to '%s'."), *Culture);
	}
}

TArray<FString> USettingsLanguageSubsystem::GetAvailableCultures()
{
	TArray<FString> Cultures = FTextLocalizationManager::Get().GetLocalizedCultureNames(ELocalizationLoadFlags::Game);
	Cultures.Sort([](const FString& A, const FString& B)
	{
		return GetDisplayName(A).CompareTo(GetDisplayName(B)) < 0;
	});
	return Cultures;
}

FText USettingsLanguageSubsystem::GetDisplayName(const FString& Culture)
{
	const FCulturePtr CultureData = FInternationalization::Get().GetCulture(Culture);
	FString Name = CultureData ? CultureData->GetNativeName() : Culture;

	// Some languages write their own name in lowercase, like "français", which looks out of place in a list
	if (!Name.IsEmpty())
	{
		Name[0] = FChar::ToUpper(Name[0]);
	}

	// The same in every language, so a player who switched by mistake can still find their own
	return FText::AsCultureInvariant(Name);
}

int32 USettingsLanguageSubsystem::FindBestMatch(const FString& Culture, const TArray<FString>& Cultures)
{
	if (Culture.IsEmpty())
	{
		return INDEX_NONE;
	}

	// The culture itself first, then its parents
	for (const FString& Candidate : FInternationalization::Get().GetPrioritizedCultureNames(Culture))
	{
		const int32 Index = Cultures.IndexOfByPredicate([&Candidate](const FString& Available) { return Available.Equals(Candidate, ESearchCase::IgnoreCase); });
		if (Index != INDEX_NONE)
		{
			return Index;
		}
	}

	return INDEX_NONE;
}

int32 USettingsLanguageSubsystem::FindDefault(const TArray<FString>& Cultures)
{
	if (Cultures.IsEmpty())
	{
		return INDEX_NONE;
	}

	int32 Index = FindBestMatch(FInternationalization::Get().GetDefaultLanguage()->GetName(), Cultures);
	if (Index == INDEX_NONE)
	{
		Index = FindBestMatch(FTextLocalizationManager::Get().GetNativeCultureName(ELocalizedTextSourceCategory::Game), Cultures);
	}

	return Index != INDEX_NONE ? Index : 0;
}
