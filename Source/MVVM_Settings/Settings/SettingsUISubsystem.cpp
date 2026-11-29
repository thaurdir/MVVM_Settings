// Fill out your copyright notice in the Description page of Project Settings.

#include "Settings/SettingsUISubsystem.h"

#include "MVVMGameSubsystem.h"
#include "Settings/SettingsGameUserSettings.h"
#include "ViewModels/TextScaleViewModel.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingsUISubsystem)

namespace SettingsUISubsystem
{
	FMVVMViewModelContext MakeTextScaleContext()
	{
		FMVVMViewModelContext Context;
		Context.ContextClass = UTextScaleViewModel::StaticClass();
		Context.ContextName = UTextScaleViewModel::ContextName;
		return Context;
	}
}

void USettingsUISubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// The global viewmodel collection lives in this subsystem, so it has to exist first
	UMVVMGameSubsystem* MVVMSubsystem = Collection.InitializeDependency<UMVVMGameSubsystem>();

	TextScaleViewModel = NewObject<UTextScaleViewModel>(this);
	if (const USettingsGameUserSettings* UserSettings = USettingsGameUserSettings::Get())
	{
		TextScaleViewModel->SetTextSize(UserSettings->TextSize);
	}

	if (MVVMSubsystem && MVVMSubsystem->GetViewModelCollection())
	{
		MVVMSubsystem->GetViewModelCollection()->AddViewModelInstance(SettingsUISubsystem::MakeTextScaleContext(), TextScaleViewModel);
	}
}

void USettingsUISubsystem::Deinitialize()
{
	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (UMVVMGameSubsystem* MVVMSubsystem = GameInstance->GetSubsystem<UMVVMGameSubsystem>())
		{
			if (MVVMSubsystem->GetViewModelCollection())
			{
				MVVMSubsystem->GetViewModelCollection()->RemoveViewModel(SettingsUISubsystem::MakeTextScaleContext());
			}
		}
	}

	Super::Deinitialize();
}
