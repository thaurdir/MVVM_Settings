// Fill out your copyright notice in the Description page of Project Settings.

#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
#include "ViewModels/AccessibilitySettingsViewModel.h"
#include "ViewModels/AudioSettingsViewModel.h"
#include "ViewModels/ControlsSettingsViewModel.h"
#include "ViewModels/OptionSettingViewModel.h"
#include "ViewModels/SettingsViewModel.h"
#include "ViewModels/SliderSettingViewModel.h"
#include "ViewModels/ToggleSettingViewModel.h"

#if WITH_DEV_AUTOMATION_TESTS

// Initialize loads the editor's saved settings, so these tests change values relative to what was loaded.
// ApplyChanges isn't tested because it would overwrite GameUserSettings.ini
BEGIN_DEFINE_SPEC(FSettingsViewModelSpec, "MVVM_Settings.Viewmodels.Root", EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)
	TStrongObjectPtr<USettingsViewModel> Root;

	// A value different from the current one, inside the slider's range
	static float OtherVolume(float Current) { return Current > 0.5f ? 0.1f : 0.9f; }
END_DEFINE_SPEC(FSettingsViewModelSpec)

void FSettingsViewModelSpec::Define()
{
	BeforeEach([this]()
	{
		Root.Reset(NewObject<USettingsViewModel>());
		Root->Initialize();
	});

	AfterEach([this]()
	{
		Root.Reset();
	});

	It("starts with no unsaved changes", [this]()
	{
		TestFalse(TEXT("HasUnsavedChanges"), Root->HasUnsavedChanges());
	});

	It("has unsaved changes after an edit, and none once it's changed back", [this]()
	{
		USliderSettingViewModel* Master = Root->GetAudio()->GetMasterVolume();
		const float Original = Master->GetValue();

		Master->SetValue(OtherVolume(Original));
		TestTrue(TEXT("After an edit"), Root->HasUnsavedChanges());

		Master->SetValue(Original);
		TestFalse(TEXT("After changing it back"), Root->HasUnsavedChanges());
	});

	It("notifies bindings only when HasUnsavedChanges changes", [this]()
	{
		int32 Notifications = 0;
		Root->AddFieldValueChangedDelegate(USettingsViewModel::FFieldNotificationClassDescriptor::bHasUnsavedChanges,
			INotifyFieldValueChanged::FFieldValueChangedDelegate::CreateLambda([&Notifications](UObject*, UE::FieldNotification::FFieldId) { ++Notifications; }));

		USliderSettingViewModel* Master = Root->GetAudio()->GetMasterVolume();
		const float Original = Master->GetValue();
		Master->SetValue(OtherVolume(Original));
		Master->SetValue(OtherVolume(Original) < 0.5f ? 0.2f : 0.8f);
		TestEqual(TEXT("Two edits"), Notifications, 1);

		Master->SetValue(Original);
		TestEqual(TEXT("Changed back"), Notifications, 2);
	});

	It("lists only the settings that changed since the last Apply", [this]()
	{
		TestEqual(TEXT("Before any edit"), Root->GetChangedSettings().Num(), 0);

		USliderSettingViewModel* Master = Root->GetAudio()->GetMasterVolume();
		UToggleSettingViewModel* InvertY = Root->GetControls()->GetInvertY();
		Master->SetValue(OtherVolume(Master->GetValue()));
		InvertY->SetValue(!InvertY->GetValue());

		const TArray<USettingViewModelBase*> Changed = Root->GetChangedSettings();
		TestEqual(TEXT("Number of changed settings"), Changed.Num(), 2);
		TestTrue(TEXT("Master Volume listed"), Changed.Contains(Master));
		TestTrue(TEXT("Invert Y listed"), Changed.Contains(InvertY));
	});

	It("reverts every tab", [this]()
	{
		USliderSettingViewModel* Master = Root->GetAudio()->GetMasterVolume();
		UToggleSettingViewModel* InvertY = Root->GetControls()->GetInvertY();
		UOptionSettingViewModel* TextSize = Root->GetAccessibility()->GetTextSize();

		const float OriginalMaster = Master->GetValue();
		const bool bOriginalInvertY = InvertY->GetValue();
		const int32 OriginalTextSize = TextSize->GetSelectedIndex();

		Master->SetValue(OtherVolume(OriginalMaster));
		InvertY->SetValue(!bOriginalInvertY);
		TextSize->SelectNext();

		Root->RevertChanges();

		TestEqual(TEXT("Master"), Master->GetValue(), OriginalMaster);
		TestTrue(TEXT("Invert Y"), InvertY->GetValue() == bOriginalInvertY);
		TestEqual(TEXT("Text size"), TextSize->GetSelectedIndex(), OriginalTextSize);
		TestFalse(TEXT("HasUnsavedChanges"), Root->HasUnsavedChanges());
	});

	It("resets to the defaults without saving them", [this]()
	{
		USliderSettingViewModel* Master = Root->GetAudio()->GetMasterVolume();
		const float OriginalMaster = Master->GetValue();
		Master->SetValue(0.25f);

		Root->ResetToDefaults();
		TestEqual(TEXT("Master at its default"), Master->GetValue(), 1.0f);
		TestEqual(TEXT("Text size at its default"), Root->GetAccessibility()->GetTextSize()->GetSelectedIndex(), 1);

		// The defaults are an edit like any other, so Revert brings back the loaded values
		Root->RevertChanges();
		TestEqual(TEXT("Master after Revert"), Master->GetValue(), OriginalMaster);
	});

	It("finds tabs by name ID", [this]()
	{
		TestTrue(TEXT("Audio"), Root->FindTabByNameId("AudioSettings") == Root->GetAudio());
		TestTrue(TEXT("Accessibility"), Root->FindTabByNameId("AccessibilitySettings") == Root->GetAccessibility());
		TestNull(TEXT("Unknown"), Root->FindTabByNameId("NotATab"));
	});
}

#endif
