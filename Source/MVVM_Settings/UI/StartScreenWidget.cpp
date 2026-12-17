// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/StartScreenWidget.h"

#include "Kismet/KismetSystemLibrary.h"
#include "Settings/SettingsText.h"
#include "UI/ConfirmationDialogWidget.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(StartScreenWidget)

DEFINE_LOG_CATEGORY_STATIC(LogStartScreen, Log, All);

UStartScreenWidget::UStartScreenWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bIsBackHandler = true;
	bIsBackActionDisplayedInActionBar = true;
}

void UStartScreenWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Set before NativeConstruct, where CommonUI registers the Back action
	OverrideBackActionDisplayName = SETTINGS_TEXT("ExitGame");
}

void UStartScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Registered on construct and unregistered on destruct, like CommonUI's Back action
	OpenSettingsActionHandle = RegisterActionBarAction(OpenSettingsAction, FSimpleDelegate::CreateUObject(this, &ThisClass::OnOpenSettingsAction));
	QuickSettingsActionHandle = RegisterActionBarAction(QuickSettingsAction, FSimpleDelegate::CreateUObject(this, &ThisClass::OnQuickSettingsAction));
}

void UStartScreenWidget::NativeDestruct()
{
	UnregisterActionBarAction(OpenSettingsActionHandle);
	UnregisterActionBarAction(QuickSettingsActionHandle);

	Super::NativeDestruct();
}

bool UStartScreenWidget::NativeOnHandleBackAction()
{
	UConfirmationDialogWidget* Dialog = ExitDialogClass ? DialogStack->AddWidget<UConfirmationDialogWidget>(ExitDialogClass) : nullptr;
	if (Dialog)
	{
		Dialog->OnResult.AddUObject(this, &ThisClass::HandleExitResult);
	}
	else
	{
		UE_LOG(LogStartScreen, Warning, TEXT("%s: no Exit Dialog Class set in Class Defaults, so Exit does nothing."), *GetName());
	}

	// Always handled. The default would close the start screen and leave nothing on screen
	return true;
}

void UStartScreenWidget::HandleExitResult(bool bConfirmed)
{
	if (bConfirmed)
	{
		UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, /*bIgnorePlatformRestrictions*/ false);
	}
}
