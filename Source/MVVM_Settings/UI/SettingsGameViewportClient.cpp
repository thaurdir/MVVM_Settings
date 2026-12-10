// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/SettingsGameViewportClient.h"

#include "InputKeyEventArgs.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "ProfilingDebugging/MiscTrace.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingsGameViewportClient)

bool USettingsGameViewportClient::InputKey(const FInputKeyEventArgs& EventArgs)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(USettingsGameViewportClient::InputKey);
	if (EventArgs.Event == IE_Pressed)
	{
		TRACE_BOOKMARK(TEXT("Input: %s"), *EventArgs.Key.ToString());
	}
	return Super::InputKey(EventArgs);
}
