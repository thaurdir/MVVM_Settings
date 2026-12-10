// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/SettingsScreenBase.h"

#include "CommonInputModeTypes.h"
#include "MVVMSubsystem.h"
#include "Settings/SettingsMenuSubsystem.h"
#include "UI/ConfirmationDialogWidget.h"
#include "View/MVVMView.h"
#include "ViewModels/SettingsViewModel.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingsScreenBase)

DEFINE_LOG_CATEGORY_STATIC(LogSettingsScreenBase, Log, All);

USettingsScreenBase::USettingsScreenBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Back (Escape / B) closes the screen
	bIsBackHandler = true;
}

void USettingsScreenBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	SettingsViewModel = USettingsMenuSubsystem::Get(GetOwningLocalPlayer())->GetSettingsViewModel();

	// Hand the viewmodel to the MVVM view. This fills the Blueprint's "Manual" viewmodel slot of the matching class
	UMVVMView* View = UMVVMSubsystem::GetViewFromUserWidget(this);
	if (!View || !View->SetViewModelByClass(SettingsViewModel))
	{
		UE_LOG(LogSettingsScreenBase, Warning,
			TEXT("%s: couldn't set the Settings Viewmodel. Add one in the widget's Viewmodels panel with Creation Type 'Manual'."),
			*GetName());
	}
}

void USettingsScreenBase::NativeConstruct()
{
	Super::NativeConstruct();
	bConstructed = true;

	// Listens only while open. The viewmodel is shared, so a closed screen in the stack's pool would still react
	SettingsViewModel->AddFieldValueChangedDelegate(USettingsViewModel::FFieldNotificationClassDescriptor::bHasUnsavedChanges,
		INotifyFieldValueChanged::FFieldValueChangedDelegate::CreateUObject(this, &ThisClass::HandleUnsavedChangesChanged));
	UpdateUnsavedChangesActions();
}

void USettingsScreenBase::NativeDestruct()
{
	bConstructed = false;
	SettingsViewModel->RemoveAllFieldValueChangedDelegates(this);
	UnregisterActionBarAction(ApplyActionHandle);
	UnregisterActionBarAction(RevertActionHandle);

	Super::NativeDestruct();
}

void USettingsScreenBase::UpdateUnsavedChangesActions()
{
	if (!bConstructed)
	{
		return;
	}

	const bool bShow = SettingsViewModel->HasUnsavedChanges();
	if (bShow && !ApplyActionHandle.IsValid())
	{
		ApplyActionHandle = RegisterActionBarAction(ApplyAction, FSimpleDelegate::CreateUObject(SettingsViewModel.Get(), &USettingsViewModel::ApplyChanges));
		RevertActionHandle = RegisterActionBarAction(RevertAction, FSimpleDelegate::CreateUObject(SettingsViewModel.Get(), &USettingsViewModel::RevertChanges));
	}
	else if (!bShow)
	{
		UnregisterActionBarAction(ApplyActionHandle);
		UnregisterActionBarAction(RevertActionHandle);
	}
}

void USettingsScreenBase::HandleUnsavedChangesChanged(UObject* ViewModel, UE::FieldNotification::FFieldId FieldId)
{
	UpdateUnsavedChangesActions();
}

TOptional<FUIInputConfig> USettingsScreenBase::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}

bool USettingsScreenBase::NativeOnHandleBackAction()
{
	if (SettingsViewModel && SettingsViewModel->HasUnsavedChanges())
	{
		if (DiscardChangesDialogClass)
		{
			if (UConfirmationDialogWidget* Dialog = DialogStack->AddWidget<UConfirmationDialogWidget>(DiscardChangesDialogClass))
			{
				Dialog->OnResult.AddUObject(this, &ThisClass::HandleDiscardChangesResult);
				return true;
			}
		}

		UE_LOG(LogSettingsScreenBase, Warning, TEXT("%s: no Discard Changes Dialog Class set. Discarding changes without asking."), *GetName());
		SettingsViewModel->RevertChanges();
	}

	return Super::NativeOnHandleBackAction();
}

void USettingsScreenBase::HandleDiscardChangesResult(bool bConfirmed)
{
	if (bConfirmed)
	{
		SettingsViewModel->RevertChanges();
		DeactivateWidget();
	}
}
