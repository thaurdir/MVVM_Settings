// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Engine/DataTable.h"
#include "Input/UIActionBindingHandle.h"
#include "MenuScreenWidget.generated.h"

/**
 * Base class for menu screens that put their own actions in the action bar. 
 * 
 * Needed because CommonUI can only register data table actions from C++
 * (Blueprint's Register UI Action takes Enhanced Input actions)
 */
UCLASS(Abstract)
class MVVM_SETTINGS_API UMenuScreenWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

protected:
	// Registers Action in the action bar, calling OnExecute when it's pressed or clicked.
	// Call from NativeConstruct or later: the router drops a widget's bindings when it's destructed
	FUIActionBindingHandle RegisterActionBarAction(const FDataTableRowHandle& Action, const FSimpleDelegate& OnExecute);

	// Removes and deletes the binding, so the same action can be registered again, and clears Handle
	void UnregisterActionBarAction(FUIActionBindingHandle& Handle);
};
