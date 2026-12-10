// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Input/UIActionBindingHandle.h"
#include "MenuScreenWidget.generated.h"

class UInputAction;

/**
 * Base class for menu screens that put their own actions in the action bar.
 *
 * Blueprint's Register UI Action could register these Enhanced Input actions too. Doing it here keeps registering and
 * unregistering together, so a screen can't leave a stale binding behind
 */
UCLASS(Abstract)
class MVVM_SETTINGS_API UMenuScreenWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

protected:
	// Registers Action in the action bar, calling OnExecute when it's pressed or clicked.
	// Call from NativeConstruct or later: the router drops a widget's bindings when it's destructed
	FUIActionBindingHandle RegisterActionBarAction(const UInputAction* Action, const FSimpleDelegate& OnExecute);

	// Removes and deletes the binding, so the same action can be registered again, and clears Handle
	void UnregisterActionBarAction(FUIActionBindingHandle& Handle);
};
