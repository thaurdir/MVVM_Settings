// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/SettingsActionRouter.h"

#include "Framework/Application/SlateApplication.h"
#include "Input/CommonAnalogCursor.h"
#include "Slate/SObjectWidget.h"
#include "UI/KeyCaptureDialogWidget.h"
#include "UI/SettingRowWidget.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingsActionRouter)

namespace
{
	class FSettingsAnalogCursor : public FCommonAnalogCursor
	{
	public:
		explicit FSettingsAnalogCursor(const UCommonUIActionRouterBase& InActionRouter)
			: FCommonAnalogCursor(InActionRouter)
		{
		}

		virtual bool ShouldVirtualAcceptSimulateMouseButton(const FKeyEvent& InKeyEvent, EInputEvent InputEvent) const override
		{
			// Without the simulated click, accept goes to the focused widget as a key press, which these widgets ignore
			const TSharedPtr<SWidget> Focused = FSlateApplication::Get().GetUserFocusedWidget(InKeyEvent.GetUserIndex());
			// The key capture dialog needs accept as a key press too, or it never sees the key to bind or reject
			if (Focused && (IsSlider(*Focused) || IsUserWidget<USettingRowWidget>(*Focused) || IsUserWidget<UKeyCaptureDialogWidget>(*Focused)))
			{
				return false;
			}

			return FCommonAnalogCursor::ShouldVirtualAcceptSimulateMouseButton(InKeyEvent, InputEvent);
		}

	private:
		static bool IsSlider(const SWidget& Widget)
		{
			static const FName SliderType(TEXT("SSlider"));
			static const FName AnalogSliderType(TEXT("SAnalogSlider"));
			return Widget.GetType() == SliderType || Widget.GetType() == AnalogSliderType;
		}

		// A user widget focused itself, like the option row, rather than a button inside it
		template <typename WidgetType>
		static bool IsUserWidget(const SWidget& Widget)
		{
			static const FName ObjectWidgetType(TEXT("SObjectWidget"));
			return Widget.GetType() == ObjectWidgetType
				&& Cast<WidgetType>(static_cast<const SObjectWidget&>(Widget).GetWidgetObject()) != nullptr;
		}
	};
}

TSharedRef<FCommonAnalogCursor> USettingsActionRouter::MakeAnalogCursor() const
{
	return FCommonAnalogCursor::CreateAnalogCursor<FSettingsAnalogCursor>(*this);
}
