// Fill out your copyright notice in the Description page of Project Settings.

#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
#include "ViewModels/ActionSettingViewModel.h"
#include "ViewModels/OptionSettingViewModel.h"
#include "ViewModels/SliderSettingViewModel.h"
#include "ViewModels/ToggleSettingViewModel.h"

#if WITH_DEV_AUTOMATION_TESTS

BEGIN_DEFINE_SPEC(FSliderSettingViewModelSpec, "MVVM_Settings.Viewmodels.Rows.Slider", EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)
	TStrongObjectPtr<USliderSettingViewModel> Slider;
	int32 ValueChangedCount = 0;
END_DEFINE_SPEC(FSliderSettingViewModelSpec)

void FSliderSettingViewModelSpec::Define()
{
	BeforeEach([this]()
	{
		Slider.Reset(NewObject<USliderSettingViewModel>());
		Slider->Configure(0.0f, 1.0f, 0.01f, 0.5f, ESliderValueFormat::Percent);

		ValueChangedCount = 0;
		Slider->OnValueChanged.AddLambda([this](USettingViewModelBase*) { ++ValueChangedCount; });
	});

	AfterEach([this]()
	{
		Slider.Reset();
	});

	It("starts at its initial value with no unsaved change", [this]()
	{
		TestEqual(TEXT("Value"), Slider->GetValue(), 0.5f);
		TestFalse(TEXT("Dirty"), Slider->IsDirty());
	});

	It("clamps values to its range", [this]()
	{
		Slider->SetValue(2.0f);
		TestEqual(TEXT("Above max"), Slider->GetValue(), 1.0f);

		Slider->SetValue(-1.0f);
		TestEqual(TEXT("Below min"), Slider->GetValue(), 0.0f);
	});

	It("is dirty after a change and clean again when moved back", [this]()
	{
		Slider->SetValue(0.8f);
		TestTrue(TEXT("Dirty after a change"), Slider->IsDirty());

		Slider->SetValue(0.5f);
		TestFalse(TEXT("Clean when moved back"), Slider->IsDirty());
	});

	It("reverts to its baseline", [this]()
	{
		Slider->SetValue(0.8f);
		Slider->RevertToBaseline();

		TestEqual(TEXT("Value"), Slider->GetValue(), 0.5f);
		TestFalse(TEXT("Dirty"), Slider->IsDirty());
	});

	It("keeps a committed value as its new baseline", [this]()
	{
		Slider->SetValue(0.8f);
		Slider->CommitBaseline();
		TestFalse(TEXT("Dirty after commit"), Slider->IsDirty());

		Slider->SetValue(0.2f);
		Slider->RevertToBaseline();
		TestEqual(TEXT("Reverted to the committed value"), Slider->GetValue(), 0.8f);
	});

	It("only broadcasts OnValueChanged when the value changes", [this]()
	{
		Slider->SetValue(0.5f);
		TestEqual(TEXT("Same value"), ValueChangedCount, 0);

		Slider->SetValue(0.6f);
		TestEqual(TEXT("New value"), ValueChangedCount, 1);

		// Clamped to the value it already has
		Slider->SetValue(1.0f);
		Slider->SetValue(5.0f);
		TestEqual(TEXT("Clamped to the same value"), ValueChangedCount, 2);
	});

	It("notifies bindings of Value and ValueText", [this]()
	{
		// The same notifications MVVM bindings listen to
		int32 ValueNotifications = 0;
		int32 ValueTextNotifications = 0;
		Slider->AddFieldValueChangedDelegate(USliderSettingViewModel::FFieldNotificationClassDescriptor::Value,
			INotifyFieldValueChanged::FFieldValueChangedDelegate::CreateLambda([&ValueNotifications](UObject*, UE::FieldNotification::FFieldId) { ++ValueNotifications; }));
		Slider->AddFieldValueChangedDelegate(USliderSettingViewModel::FFieldNotificationClassDescriptor::GetValueText,
			INotifyFieldValueChanged::FFieldValueChangedDelegate::CreateLambda([&ValueTextNotifications](UObject*, UE::FieldNotification::FFieldId) { ++ValueTextNotifications; }));

		Slider->SetValue(0.75f);
		Slider->SetValue(0.75f);

		TestEqual(TEXT("Value notifications"), ValueNotifications, 1);
		TestEqual(TEXT("ValueText notifications"), ValueTextNotifications, 1);
	});
}

BEGIN_DEFINE_SPEC(FOptionSettingViewModelSpec, "MVVM_Settings.Viewmodels.Rows.Option", EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)
	TStrongObjectPtr<UOptionSettingViewModel> Option;
	const FText UnselectedText = FText::FromString(TEXT("Custom"));
END_DEFINE_SPEC(FOptionSettingViewModelSpec)

void FOptionSettingViewModelSpec::Define()
{
	BeforeEach([this]()
	{
		Option.Reset(NewObject<UOptionSettingViewModel>());
		Option->Configure({ FText::FromString(TEXT("A")), FText::FromString(TEXT("B")), FText::FromString(TEXT("C")) }, 1, UnselectedText);
	});

	AfterEach([this]()
	{
		Option.Reset();
	});

	It("starts at its initial option with no unsaved change", [this]()
	{
		TestEqual(TEXT("Index"), Option->GetSelectedIndex(), 1);
		TestEqual(TEXT("Text"), Option->GetSelectedOptionText().ToString(), FString(TEXT("B")));
		TestFalse(TEXT("Dirty"), Option->IsDirty());
	});

	It("wraps around in both directions", [this]()
	{
		Option->SetSelectedIndex(2);
		Option->SelectNext();
		TestEqual(TEXT("Next from the last option"), Option->GetSelectedIndex(), 0);

		Option->SelectPrevious();
		TestEqual(TEXT("Previous from the first option"), Option->GetSelectedIndex(), 2);
	});

	It("steps to the first or last option when nothing is selected", [this]()
	{
		Option->SetSelectedIndex(INDEX_NONE);
		Option->SelectNext();
		TestEqual(TEXT("Next"), Option->GetSelectedIndex(), 0);

		Option->SetSelectedIndex(INDEX_NONE);
		Option->SelectPrevious();
		TestEqual(TEXT("Previous"), Option->GetSelectedIndex(), 2);
	});

	It("shows the unselected text when nothing is selected", [this]()
	{
		Option->SetSelectedIndex(INDEX_NONE);
		TestEqual(TEXT("Text"), Option->GetSelectedOptionText().ToString(), UnselectedText.ToString());
	});

	It("ignores an index outside its options", [this]()
	{
		Option->SetSelectedIndex(5);
		TestEqual(TEXT("Index"), Option->GetSelectedIndex(), 1);
	});

	It("doesn't step while it isn't editable, but can still be set from code", [this]()
	{
		Option->SetIsEditable(false);
		Option->SelectNext();
		Option->SelectPrevious();
		TestEqual(TEXT("After stepping"), Option->GetSelectedIndex(), 1);

		// Loading settings and Revert still set the value directly
		Option->SetSelectedIndex(2);
		TestEqual(TEXT("Set from code"), Option->GetSelectedIndex(), 2);
	});

	It("reverts to its baseline", [this]()
	{
		Option->SelectNext();
		TestTrue(TEXT("Dirty after a change"), Option->IsDirty());

		Option->RevertToBaseline();
		TestEqual(TEXT("Index"), Option->GetSelectedIndex(), 1);
		TestFalse(TEXT("Dirty after revert"), Option->IsDirty());
	});
}

BEGIN_DEFINE_SPEC(FToggleSettingViewModelSpec, "MVVM_Settings.Viewmodels.Rows.Toggle", EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)
	TStrongObjectPtr<UToggleSettingViewModel> Toggle;
END_DEFINE_SPEC(FToggleSettingViewModelSpec)

void FToggleSettingViewModelSpec::Define()
{
	BeforeEach([this]()
	{
		Toggle.Reset(NewObject<UToggleSettingViewModel>());
		Toggle->Configure(true);
	});

	AfterEach([this]()
	{
		Toggle.Reset();
	});

	It("flips its value and tracks the change", [this]()
	{
		Toggle->Toggle();
		TestFalse(TEXT("Value"), Toggle->GetValue());
		TestTrue(TEXT("Dirty"), Toggle->IsDirty());

		Toggle->Toggle();
		TestFalse(TEXT("Clean when flipped back"), Toggle->IsDirty());
	});

	It("doesn't flip while it isn't editable", [this]()
	{
		Toggle->SetIsEditable(false);
		Toggle->Toggle();
		TestTrue(TEXT("Value"), Toggle->GetValue());
	});

	It("reverts to its baseline", [this]()
	{
		Toggle->SetValue(false);
		Toggle->RevertToBaseline();
		TestTrue(TEXT("Value"), Toggle->GetValue());
		TestFalse(TEXT("Dirty"), Toggle->IsDirty());
	});
}

BEGIN_DEFINE_SPEC(FActionSettingViewModelSpec, "MVVM_Settings.Viewmodels.Rows.Action", EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)
	TStrongObjectPtr<UActionSettingViewModel> Action;
	int32 Activations = 0;
END_DEFINE_SPEC(FActionSettingViewModelSpec)

void FActionSettingViewModelSpec::Define()
{
	BeforeEach([this]()
	{
		Action.Reset(NewObject<UActionSettingViewModel>());
		Action->Configure(FText::FromString(TEXT("Open")));
		Activations = 0;
		Action->OnActivated.AddLambda([this](UActionSettingViewModel*) { ++Activations; });
	});

	AfterEach([this]()
	{
		Action.Reset();
	});

	It("broadcasts once per activation and never has unsaved changes", [this]()
	{
		Action->Activate();
		Action->Activate();
		TestEqual(TEXT("Activations"), Activations, 2);
		TestFalse(TEXT("Dirty"), Action->IsDirty());
	});

	It("does nothing while it isn't editable", [this]()
	{
		Action->SetIsEditable(false);
		Action->Activate();
		TestEqual(TEXT("Activations"), Activations, 0);
	});
}

#endif
